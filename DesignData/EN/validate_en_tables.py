#!/usr/bin/env python3
"""Comprehensive validator for all 8 English DataTable CSVs in E:\\SHIFT\\DesignData\\EN."""

import csv
import os
import re
import sys
from collections import defaultdict

BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZH_DIR = BASE_DIR
EN_DIR = os.path.join(BASE_DIR, "EN")

TABLES = [
    ("DT_ShiftColleagues.csv", "DT_ShiftColleagues_EN.csv"),
    ("DT_ShiftCards.csv", "DT_ShiftCards_EN.csv"),
    ("DT_ShiftEvents.csv", "DT_ShiftEvents_EN.csv"),
    ("DT_ShiftReplies.csv", "DT_ShiftReplies_EN.csv"),
    ("DT_ShiftPerks.csv", "DT_ShiftPerks_EN.csv"),
    ("DT_ShiftMorningStory.csv", "DT_ShiftMorningStory_EN.csv"),
    ("DT_ShiftRichKeywords.csv", "DT_ShiftRichKeywords_EN.csv"),
    ("DT_ShiftPlaystyleTitles.csv", "DT_ShiftPlaystyleTitles_EN.csv"),
]

VALID_CARD_TYPES = {"OWN IT", "GRIND", "SLACK", "BLAME", "STAB", "SPIN"}
VALID_COLLEAGUE_IDS = {"None", "Li", "Zhang", "Chen"}
VALID_EVENT_TYPES = {"TypeA", "TypeB", "TypeC"}
VALID_STYLE_TAGS = {"col", "warn", "kw", "dim"}

FORBIDDEN_CHARS = set("‘’“”—·：「」【】▶⏭✓✅⇄⚡💬🎯💣😇🎭⌨⏰☕")


def read_csv_checked(path, errors):
    with open(path, "rb") as fb:
        raw = fb.read()
    if raw.startswith(b"\xef\xbb\xbf"):
        errors.append(f"{os.path.basename(path)}: must NOT have UTF-8 BOM")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        errors.append(f"{os.path.basename(path)}: invalid UTF-8: {exc}")
        return [], []

    lines = text.splitlines()
    reader = csv.reader(lines)
    rows = list(reader)
    if not rows:
        errors.append(f"{os.path.basename(path)}: empty CSV")
        return [], []
    header = rows[0]
    for idx, row in enumerate(rows[1:], start=2):
        if len(row) != len(header):
            errors.append(
                f"{os.path.basename(path)} line {idx}: expected {len(header)} columns, got {len(row)} -> {row[:2]}"
            )
    dict_rows = [dict(zip(header, r)) for r in rows[1:] if len(r) == len(header)]
    return header, dict_rows


def check_ascii_clean(file_label, row_id, field, val, errors):
    for ch in val:
        if ch in FORBIDDEN_CHARS or ord(ch) > 0x7E or (ord(ch) < 0x20 and ch not in "\r\n\t"):
            errors.append(f"{file_label}[{row_id}].{field}: forbidden/non-ASCII char U+{ord(ch):04X} ({ch!r}) in {val!r}")
            break


def parse_ue_struct(raw, ctx, errors):
    """Strict Unreal DataTable nested struct parser matching UE's FProperty::ImportText CSV format."""
    s = raw.strip()
    if not (s.startswith("(") and s.endswith(")")):
        errors.append(f"{ctx}: struct must be wrapped in (...), got {raw!r}")
        return {}
    inner = s[1:-1]
    result = {}
    i = 0
    n = len(inner)
    while i < n:
        while i < n and inner[i] in " \t,":
            i += 1
        if i >= n:
            break
        eq = inner.find("=", i)
        if eq == -1:
            errors.append(f"{ctx}: missing '=' near index {i} in {inner[i:]!r}")
            break
        key = inner[i:eq].strip()
        i = eq + 1
        if i >= n:
            errors.append(f"{ctx}.{key}: unexpected end after '='")
            break
        if inner[i] == '"':
            # UE FString/FText CSV quoted value: "..." with "" for escaped quote
            i += 1
            chars = []
            closed = False
            while i < n:
                if inner[i] == '"':
                    if i + 1 < n and inner[i + 1] == '"':
                        errors.append(
                            f"{ctx}.{key}: contains literal double-quote inside nested struct string (must use single quote ')"
                        )
                        chars.append('"')
                        i += 2
                        continue
                    closed = True
                    i += 1
                    break
                chars.append(inner[i])
                i += 1
            if not closed:
                errors.append(f"{ctx}.{key}: unterminated quoted string in struct")
            val = "".join(chars)
        elif inner[i] == "(":
            depth = 0
            start = i
            in_q = False
            while i < n:
                ch = inner[i]
                if ch == '"':
                    in_q = not in_q
                elif not in_q:
                    if ch == "(":
                        depth += 1
                    elif ch == ")":
                        depth -= 1
                        if depth == 0:
                            i += 1
                            break
                i += 1
            if depth != 0:
                errors.append(f"{ctx}.{key}: unbalanced parens in nested struct")
            val = parse_ue_struct(inner[start:i], f"{ctx}.{key}", errors)
        else:
            start = i
            while i < n and inner[i] != ",":
                i += 1
            val = inner[start:i].strip()
        result[key] = val
    return result


def parse_ue_array(raw, ctx, errors):
    s = raw.strip()
    if not (s.startswith("(") and s.endswith(")")):
        errors.append(f"{ctx}: array must be wrapped in (...), got {raw!r}")
        return []
    inner = s[1:-1].strip()
    if not inner:
        return []
    return [x.strip() for x in inner.split(",")]


def score_choice(choice_dict):
    attr = choice_dict["ChoiceAttribute"]
    kpi = int(attr["KPI"])
    energy = int(attr["Energy"])
    blame = int(attr["Blame"])
    col_change = int(choice_dict["ColleagueBlameChange"])
    # Higher KPI, higher Energy, lower player Blame is clearly better.
    # For colleague defuse (col_change < 0), saving colleague boom is positive utility when player isn't penalized with Blame.
    return (kpi * 3) + (energy * 2) - (blame * 4) + (-col_change if blame <= 0 else 0)


def resolve_speaker_colleague_id(name, role):
    combined = f"{name} {role}"
    # 1. Seated colleagues
    if any(k in combined for k in ("小李", "实习", "Leo", "Intern")):
        return "Li"
    if any(k in combined for k in ("老张", "张哥", "外包", "Hank", "Contractor", "Vendor")):
        return "Zhang"
    if any(k in combined for k in ("陈哥", "王哥", "Chad")):
        return "Chen"
    # 2. Non-seated exec / HR before Product / PM
    non_seated = ("HR", "人事", "行政", "老板", "总监", "主管", "组长", "领导", "Director", "Boss", "VP", "Brenda", "People Ops", "Culture Ops")
    if any(k in combined for k in non_seated):
        return "None"
    # 3. Product / PM fallback
    if any(k in combined for k in ("产品", "Product", "PM")):
        return "Chen"
    return "None"


def resolve_speaker_avatar(name, role, fallback_event_type):
    col_id = resolve_speaker_colleague_id(name, role)
    if col_id != "None":
        return col_id
    combined = f"{name} {role}"
    if any(k in combined for k in ("HR", "人事", "行政", "Brenda", "People Ops", "Culture Ops")):
        return "HR"
    if any(k in combined for k in ("老板", "总监", "主管", "组长", "领导", "Director", "Boss", "VP")):
        return "Boss"
    if fallback_event_type == "TypeB":
        return "Chen"
    if fallback_event_type == "TypeC":
        return "HR"
    return "Boss"


def main():
    errors = []
    warnings = []

    zh_data = {}
    en_data = {}

    for zh_name, en_name in TABLES:
        zh_h, zh_rows = read_csv_checked(os.path.join(ZH_DIR, zh_name), errors)
        en_h, en_rows = read_csv_checked(os.path.join(EN_DIR, en_name), errors)
        if zh_h != en_h:
            errors.append(f"{en_name}: header mismatch.\n  ZH={zh_h}\n  EN={en_h}")
        if len(zh_rows) != len(en_rows):
            errors.append(f"{en_name}: row count mismatch (ZH={len(zh_rows)}, EN={len(en_rows)})")
        else:
            for idx, (zr, er) in enumerate(zip(zh_rows, en_rows), start=1):
                if zr.get("---") != er.get("---"):
                    errors.append(f"{en_name} row {idx}: RowName mismatch (ZH={zr.get('---')}, EN={er.get('---')})")
        zh_data[zh_name] = zh_rows
        en_data[en_name] = en_rows

        for r in en_rows:
            row_id = r.get("---", "?")
            for field, val in r.items():
                check_ascii_clean(en_name, row_id, field, val, errors)

    # 1. DT_ShiftColleagues_EN
    colleagues = en_data["DT_ShiftColleagues_EN.csv"]
    zh_colleagues = zh_data["DT_ShiftColleagues.csv"]
    expected_col_glossary = {
        "Li": ("Leo", "Intern Leo", "HR RECEIPT BOMB", "Leo's Grudge", "Next SAN cost x2", "Leo's Grudge: SAN cost x2"),
        "Zhang": ("Hank", "Contractor Hank", "RAGE QUIT", "Hank's Slacking", "Next KPI gain -1", "Hank's Slacking: KPI -1"),
        "Chen": ("Chad", "PM Chad", "ALL-HANDS AMBUSH", "Chad's Snitch", "Next Blame +1", "Chad's Snitch: Blame +1"),
    }
    for zr, er in zip(zh_colleagues, colleagues):
        cid = er["ColleagueId"]
        for k in ("ColleagueId", "bLeavesOnBoom", "CoverShiftMinBlame", "CoverShiftEffectType", "DebuffType"):
            if zr[k] != er[k]:
                errors.append(f"Colleagues[{cid}].{k}: parity mismatch ZH={zr[k]} EN={er[k]}")
        for attr_k in ("BoomPunish", "CoverShiftBonus"):
            zp = parse_ue_struct(zr[attr_k], f"ZH.Colleagues[{cid}].{attr_k}", errors)
            ep = parse_ue_struct(er[attr_k], f"EN.Colleagues[{cid}].{attr_k}", errors)
            if zp != ep:
                errors.append(f"Colleagues[{cid}].{attr_k}: attribute mismatch ZH={zp} EN={ep}")
        exp = expected_col_glossary.get(cid)
        if exp:
            sn, fn, bt, dt, dsr, dch = exp
            checks = [("ShortName", sn), ("FullName", fn), ("BoomTitle", bt), ("DebuffTitle", dt), ("DebuffShortRule", dsr), ("DebuffCardHint", dch)]
            for field, want in checks:
                if er[field] != want:
                    errors.append(f"Colleagues[{cid}].{field}: expected {want!r}, got {er[field]!r}")

    # 2. DT_ShiftCards_EN
    cards = en_data["DT_ShiftCards_EN.csv"]
    zh_cards = zh_data["DT_ShiftCards.csv"]
    card_reply_groups = {}
    for zr, er in zip(zh_cards, cards):
        cid = er["CardId"]
        if er["CardId"] != zr["CardId"] or er["CardId"] != er["---"]:
            errors.append(f"Cards[{cid}]: CardId mismatch")
        if er["DrawWeight"] != zr["DrawWeight"]:
            errors.append(f"Cards[{cid}].DrawWeight: mismatch ZH={zr['DrawWeight']} EN={er['DrawWeight']}")
        if er["CardTitle"].startswith("["):
            errors.append(f"Cards[{cid}].CardTitle: must not start with '['")
        if len(er["CardTitle"]) > 18:
            errors.append(f"Cards[{cid}].CardTitle too long ({len(er['CardTitle'])} > 18): {er['CardTitle']!r}")

        z_fit = parse_ue_array(zr["FitEventTypes"], f"ZH.Cards[{cid}].FitEventTypes", errors)
        e_fit = parse_ue_array(er["FitEventTypes"], f"EN.Cards[{cid}].FitEventTypes", errors)
        if z_fit != e_fit:
            errors.append(f"Cards[{cid}].FitEventTypes: mismatch ZH={z_fit} EN={e_fit}")
        for ft in e_fit:
            if ft not in VALID_EVENT_TYPES:
                errors.append(f"Cards[{cid}].FitEventTypes: invalid enum {ft!r}")

        parsed_sides = {}
        for side_name in ("FrontSide", "BackSide"):
            zs = parse_ue_struct(zr[side_name], f"ZH.Cards[{cid}].{side_name}", errors)
            es = parse_ue_struct(er[side_name], f"EN.Cards[{cid}].{side_name}", errors)
            parsed_sides[side_name] = es
            for k in ("CardAttribute", "TargetColleagueId", "ColleagueBlame", "ReplyGroupId"):
                if zs.get(k) != es.get(k):
                    errors.append(f"Cards[{cid}].{side_name}.{k}: mismatch ZH={zs.get(k)} EN={es.get(k)}")
            if es.get("TargetColleagueId") not in VALID_COLLEAGUE_IDS:
                errors.append(f"Cards[{cid}].{side_name}.TargetColleagueId invalid: {es.get('TargetColleagueId')!r}")
            ct = es.get("CardType", "")
            if ct not in VALID_CARD_TYPES or len(ct) > 6:
                errors.append(f"Cards[{cid}].{side_name}.CardType invalid/long: {ct!r}")
            cd = es.get("CardDesc", "")
            if not (1 <= len(cd) <= 58):
                errors.append(f"Cards[{cid}].{side_name}.CardDesc len {len(cd)} > 58: {cd!r}")
            ccd = es.get("ConciseDesc", "")
            if not (1 <= len(ccd) <= 38):
                errors.append(f"Cards[{cid}].{side_name}.ConciseDesc len {len(ccd)} > 38: {ccd!r}")
            card_reply_groups.setdefault(es.get("ReplyGroupId", ""), []).append((cid, side_name, e_fit))

        f_tgt = parsed_sides["FrontSide"].get("TargetColleagueId")
        b_tgt = parsed_sides["BackSide"].get("TargetColleagueId")
        if f_tgt != "None" and f_tgt == b_tgt:
            errors.append(f"Cards[{cid}]: both FrontSide and BackSide target {f_tgt} (deadlock risk)")

    # 3. DT_ShiftEvents_EN
    events = en_data["DT_ShiftEvents_EN.csv"]
    zh_events = zh_data["DT_ShiftEvents.csv"]
    events_by_type = defaultdict(list)
    for zr, er in zip(zh_events, events):
        eid = er["EventId"]
        if er["EventId"] != zr["EventId"] or er["EventId"] != er["---"]:
            errors.append(f"Events[{eid}]: EventId mismatch")
        if er["EventType"] != zr["EventType"] or er["EventType"] not in VALID_EVENT_TYPES:
            errors.append(f"Events[{eid}].EventType mismatch")
        zp = parse_ue_struct(zr["RawPunish"], f"ZH.Events[{eid}].RawPunish", errors)
        ep = parse_ue_struct(er["RawPunish"], f"EN.Events[{eid}].RawPunish", errors)
        if zp != ep:
            errors.append(f"Events[{eid}].RawPunish mismatch ZH={zp} EN={ep}")

        if er["SpeakerRole"].startswith("·"):
            errors.append(f"Events[{eid}].SpeakerRole has leading middot")
        for field, max_len in [("SpeakerName", 14), ("SpeakerRole", 14), ("ConciseText", 54), ("DialogueText", 115), ("RawReplyText", 62)]:
            if len(er[field]) > max_len:
                errors.append(f"Events[{eid}].{field} len {len(er[field])} > {max_len}: {er[field]!r}")

        # Avatar collision rule on TypeB non-Chad events
        if er["EventType"] == "TypeB" and er["SpeakerName"] != "Chad":
            if "product" in er["SpeakerRole"].lower() or re.search(r"\bpm\b", er["SpeakerRole"], re.IGNORECASE):
                errors.append(f"Events[{eid}]: TypeB non-Chad SpeakerRole must not contain Product/PM: {er['SpeakerRole']!r}")

        # Expected speaker check vs ZH
        z_av = resolve_speaker_avatar(zr["SpeakerName"], zr["SpeakerRole"], zr["EventType"])
        e_av = resolve_speaker_avatar(er["SpeakerName"], er["SpeakerRole"], er["EventType"])
        if z_av != e_av:
            errors.append(f"Events[{eid}]: avatar routing mismatch ZH->{z_av} vs EN->{e_av}")

        events_by_type[er["EventType"]].append(er)

    # 4. DT_ShiftReplies_EN
    replies = en_data["DT_ShiftReplies_EN.csv"]
    zh_replies = zh_data["DT_ShiftReplies.csv"]
    replies_by_group = defaultdict(list)
    zh_replies_by_group = defaultdict(list)

    for zr, er in zip(zh_replies, replies):
        rid = er["---"]
        if er["ReplyGroupId"] != zr["ReplyGroupId"]:
            errors.append(f"Replies[{rid}].ReplyGroupId mismatch")
        if er["ResponderName"].endswith(":"):
            errors.append(f"Replies[{rid}].ResponderName has trailing ':'")
        if len(er["ResponderName"]) > 14:
            errors.append(f"Replies[{rid}].ResponderName len {len(er['ResponderName'])} > 14")
        if len(er["ReplyText"]) > 125:
            errors.append(f"Replies[{rid}].ReplyText len {len(er['ReplyText'])} > 125: {er['ReplyText']!r}")

        zo_map = {}
        eo_map = {}
        for opt_name in ("KeepOption", "ShiftOption"):
            zo = parse_ue_struct(zr[opt_name], f"ZH.Replies[{rid}].{opt_name}", errors)
            eo = parse_ue_struct(er[opt_name], f"EN.Replies[{rid}].{opt_name}", errors)
            zo_map[opt_name] = zo
            eo_map[opt_name] = eo
            for k in ("ChoiceAttribute", "ColleagueId", "ColleagueBlameChange"):
                if zo.get(k) != eo.get(k):
                    errors.append(f"Replies[{rid}].{opt_name}.{k}: mismatch ZH={zo.get(k)} EN={eo.get(k)}")
            if eo.get("ColleagueId") not in VALID_COLLEAGUE_IDS:
                errors.append(f"Replies[{rid}].{opt_name}.ColleagueId invalid: {eo.get('ColleagueId')!r}")
            cl = eo.get("ChoiceLabel", "")
            ps = eo.get("PlayerSay", "")
            rs = eo.get("ResultSummary", "")
            if len(cl) > 22:
                errors.append(f"Replies[{rid}].{opt_name}.ChoiceLabel len {len(cl)} > 22: {cl!r}")
            if opt_name == "KeepOption" and "[Space]" not in cl:
                errors.append(f"Replies[{rid}].KeepOption.ChoiceLabel missing [Space]: {cl!r}")
            if opt_name == "ShiftOption" and not cl.startswith("SHIFT "):
                errors.append(f"Replies[{rid}].ShiftOption.ChoiceLabel must start with 'SHIFT ': {cl!r}")
            if len(ps) > 72:
                errors.append(f"Replies[{rid}].{opt_name}.PlayerSay len {len(ps)} > 72: {ps!r}")
            if (ps.startswith("'") and ps.endswith("'")) or (ps.startswith('"') and ps.endswith('"')):
                errors.append(f"Replies[{rid}].{opt_name}.PlayerSay must not have outer quotes: {ps!r}")
            if len(rs) > 92:
                errors.append(f"Replies[{rid}].{opt_name}.ResultSummary len {len(rs)} > 92: {rs!r}")

        # Avatar routing check across all events the parent card can play against
        # Note: C++ (ShiftMainWidget / ShiftSpeechBubbleWidget / ShiftDesktopIMWidget) only passes
        # CurrentEvent.SpeakerRole when ResponderName == CurrentEvent.SpeakerName; otherwise "".
        rg = er["ReplyGroupId"]
        card_links = card_reply_groups.get(rg, [])
        for _, _, fit_types in card_links:
            target_ev_types = fit_types if fit_types else list(VALID_EVENT_TYPES)
            for et in target_ev_types:
                for ev in events_by_type[et]:
                    z_role = ev["SpeakerRole"] if zr["ResponderName"] == "" else ""
                    z_ev_av = resolve_speaker_avatar(zr["ResponderName"], z_role, et)
                    e_role = ev["SpeakerRole"] if er["ResponderName"] == ev["SpeakerName"] else ""
                    e_av = resolve_speaker_avatar(er["ResponderName"], e_role, et)
                    if e_av != z_ev_av:
                        errors.append(
                            f"Avatar routing collision on {rid} ({er['ResponderName']}) x {ev['EventId']} ({e_role}): "
                            f"expected {z_ev_av}, got {e_av}"
                        )

        replies_by_group[rg].append((rid, eo_map))
        zh_replies_by_group[rg].append((rid, zo_map))

    # Foreign keys & polarity check
    for rg, refs in card_reply_groups.items():
        if not rg:
            errors.append(f"Card has empty ReplyGroupId: {refs}")
            continue
        branches = replies_by_group.get(rg, [])
        if len(branches) < 2:
            errors.append(f"ReplyGroupId {rg}: expected >= 2 branches, found {len(branches)}")
            continue
        keep_wins = 0
        shift_wins = 0
        for rid, omap in branches:
            ks = score_choice(omap["KeepOption"])
            ss = score_choice(omap["ShiftOption"])
            if ks > ss:
                keep_wins += 1
            elif ss > ks:
                shift_wins += 1
            else:
                errors.append(f"Replies[{rid}]: Keep and Shift utility tie (ks={ks}, ss={ss})")
        if keep_wins == 0 or shift_wins == 0:
            errors.append(f"ReplyGroupId {rg}: missing keep-vs-shift polarity (keep_wins={keep_wins}, shift_wins={shift_wins})")

    for rg in replies_by_group:
        if rg not in card_reply_groups:
            errors.append(f"Orphan ReplyGroupId in DT_ShiftReplies_EN: {rg}")

    # 5. DT_ShiftPerks_EN
    for zr, er in zip(zh_data["DT_ShiftPerks.csv"], en_data["DT_ShiftPerks_EN.csv"]):
        pid = er["PerkId"]
        for k in ("PerkId", "Category", "EffectType", "IconType", "Magnitude", "DailyCharges", "bUseDarkCardStyle"):
            if zr[k] != er[k]:
                errors.append(f"Perks[{pid}].{k}: mismatch ZH={zr[k]} EN={er[k]}")
        if not er["Title"] or not er["TagLabel"] or not er["EffectDesc"] or not er["FlavorText"]:
            errors.append(f"Perks[{pid}]: empty text field")

    # 6. DT_ShiftMorningStory_EN
    for zr, er in zip(zh_data["DT_ShiftMorningStory.csv"], en_data["DT_ShiftMorningStory_EN.csv"]):
        mid = er["---"]
        for k in ("TriggerType", "DayIndex", "LineOrder", "ReactivePriority", "TriggerColleagueId", "TriggerThreshold", "Speaker", "bAngryExpression", "FallbackSpeakerIfLeft"):
            if zr[k] != er[k]:
                errors.append(f"MorningStory[{mid}].{k}: mismatch ZH={zr[k]} EN={er[k]}")
        if bool(zr["FallbackLineIfLeft"].strip()) != bool(er["FallbackLineIfLeft"].strip()):
            errors.append(f"MorningStory[{mid}].FallbackLineIfLeft presence mismatch")
        if bool(zr["DarkThoughtText"].strip()) != bool(er["DarkThoughtText"].strip()):
            errors.append(f"MorningStory[{mid}].DarkThoughtText presence mismatch")

    # 7. DT_ShiftRichKeywords_EN
    kw_rows = en_data["DT_ShiftRichKeywords_EN.csv"]
    if not (85 <= len(kw_rows) <= 100):
        errors.append(f"RichKeywords count {len(kw_rows)} outside [85, 100]")
    prev_len = 10**9
    prev_sort = -10**9
    seen_kws = set()
    all_searchable = (
        [r["DialogueText"] for r in events]
        + [r["ConciseText"] for r in events]
        + [r["ReplyText"] for r in replies]
        + [r["LineText"] for r in en_data["DT_ShiftMorningStory_EN.csv"]]
        + [r["DarkThoughtText"] for r in en_data["DT_ShiftMorningStory_EN.csv"] if r["DarkThoughtText"]]
    )
    dead_kws = []
    for r in kw_rows:
        kid = r["---"]
        kw = r["Keyword"]
        tag = r["StyleTag"]
        so = int(r["SortOrder"])
        if tag not in VALID_STYLE_TAGS:
            errors.append(f"RichKeywords[{kid}].StyleTag invalid: {tag!r}")
        if so <= prev_sort:
            errors.append(f"RichKeywords[{kid}].SortOrder {so} not strictly ascending after {prev_sort}")
        if len(kw) > prev_len:
            errors.append(f"RichKeywords[{kid}] len({kw!r})={len(kw)} > prev len {prev_len} (must be longest-first by SortOrder)")
        if kw.lower() in seen_kws:
            errors.append(f"RichKeywords[{kid}] duplicate keyword {kw!r}")
        seen_kws.add(kw.lower())
        prev_len = len(kw)
        prev_sort = so
        pat = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(kw) + r"(?![A-Za-z0-9_])", re.IGNORECASE)
        if not any(pat.search(txt) for txt in all_searchable):
            dead_kws.append(kw)
    if dead_kws:
        errors.append(f"RichKeywords dead terms (0 matches in game text): {dead_kws}")

    # 8. DT_ShiftPlaystyleTitles_EN
    title_cols = [
        "Priority", "OutcomeFilter", "bRequireEnergyZero", "bRequireNearLimitOrSecondWind",
        "MinTotalKPI", "MinShiftCount", "MinBlamePassCount", "MaxBlamePassCount",
        "MinSlackCount", "MinCoverShiftCount", "MinColleaguesLeft", "MaxColleaguesLeft",
    ]
    for zr, er in zip(zh_data["DT_ShiftPlaystyleTitles.csv"], en_data["DT_ShiftPlaystyleTitles_EN.csv"]):
        tid = er["---"]
        for k in title_cols:
            if zr[k] != er[k]:
                errors.append(f"PlaystyleTitles[{tid}].{k}: mismatch ZH={zr[k]} EN={er[k]}")
        if not er["TitleText"].startswith("[") or not er["TitleText"].endswith("]"):
            errors.append(f"PlaystyleTitles[{tid}].TitleText should use ASCII [...]: {er['TitleText']!r}")

    # Report summary stats
    print("=== SHIFT EN DATATABLE VALIDATION ===")
    for _, en_name in TABLES:
        print(f"  [OK] {en_name}: {len(en_data[en_name])} rows")
    print(f"  Cards: {len(cards)} | Events: A={len(events_by_type['TypeA'])}, B={len(events_by_type['TypeB'])}, C={len(events_by_type['TypeC'])}")
    print(f"  ReplyGroups: {len(replies_by_group)} ({len(replies)} branches) | RichKeywords: {len(kw_rows)} (longest={len(kw_rows[0]['Keyword'])} -> shortest={len(kw_rows[-1]['Keyword'])})")

    if warnings:
        print("\nWARNINGS:")
        for w in warnings:
            print("  WARN:", w)

    if errors:
        print(f"\nFAILED with {len(errors)} error(s):")
        for e in errors:
            print("  ERROR:", e)
        return 1

    print("\nALL CHECKS PASSED (exit code 0)!")
    return 0


if __name__ == "__main__":
    sys.exit(main())
