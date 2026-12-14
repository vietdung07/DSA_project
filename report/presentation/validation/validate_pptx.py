# -*- coding: utf-8 -*-
"""Automated structural, editability, and scope validator for main.pptx."""

from __future__ import annotations

from pathlib import Path
from pptx import Presentation

PPTX_PATH = Path(r"D:\project\report\presentation\main.pptx")
REPORT_OUT = Path(r"D:\project\report\presentation\validation\validation_report.txt")

FORBIDDEN_TERMS = [
    "DoubleLinkedList",
    "MaintenanceManagement",
    "StatisticsAndReports",
    "ServiceManagement",
    "ProcessVIP(",
    "CleaningRequest",
    "MaintenanceRequest",
]


def main() -> None:
    prs = Presentation(str(PPTX_PATH))
    lines = []
    lines.append(f"PPTX File: {PPTX_PATH}")
    lines.append(f"File Size: {PPTX_PATH.stat().st_size:,} bytes")
    lines.append(
        f"Slide Dimensions: {prs.slide_width/914400:.2f} x {prs.slide_height/914400:.2f} in"
    )
    lines.append(f"Total Slides: {len(prs.slides)} (Limit <= 30) -> {'PASS' if len(prs.slides) <= 30 else 'FAIL'}")
    lines.append(f"Slide Masters: {len(prs.slide_masters)} | Slide Layouts: {len(prs.slide_layouts)}")

    total_tables = 0
    total_charts = 0
    total_pictures = 0
    empty_slides = []
    missing_notes = []
    forbidden_hits = []
    layout_usage = {}

    for idx, slide in enumerate(prs.slides, start=1):
        lname = slide.slide_layout.name
        layout_usage[lname] = layout_usage.get(lname, 0) + 1
        texts = []
        for shp in slide.shapes:
            if shp.has_text_frame:
                t = shp.text_frame.text.strip()
                if t:
                    texts.append(t)
            if shp.has_table:
                total_tables += 1
                for row in shp.table.rows:
                    for cell in row.cells:
                        ct = cell.text.strip()
                        if ct:
                            texts.append(ct)
            if shp.has_chart:
                total_charts += 1
            if shp.shape_type == 13:  # PICTURE
                total_pictures += 1

        joined = "\n".join(texts)
        if not joined.strip():
            empty_slides.append(idx)

        notes = ""
        if slide.has_notes_slide:
            notes = slide.notes_slide.notes_text_frame.text.strip()
        if not notes:
            missing_notes.append(idx)

        combined = joined + "\n" + notes
        for term in FORBIDDEN_TERMS:
            if term.lower() in combined.lower():
                forbidden_hits.append((idx, term))

    lines.append(f"Editable Native Tables: {total_tables}")
    lines.append(f"Editable Native Charts: {total_charts}")
    lines.append(f"Embedded Pictures (logos): {total_pictures}")
    lines.append(f"Empty Slides: {empty_slides} -> {'PASS' if not empty_slides else 'FAIL'}")
    lines.append(f"Slides Missing Speaker Notes: {missing_notes} -> {'PASS' if not missing_notes else 'FAIL'}")
    lines.append(f"Out-of-Scope / Forbidden Term Hits: {forbidden_hits} -> {'PASS' if not forbidden_hits else 'FAIL'}")
    lines.append("Template Layout Reuse Breakdown:")
    for k, v in sorted(layout_usage.items()):
        lines.append(f"  - {k}: {v} slide(s)")

    report = "\n".join(lines) + "\n"
    REPORT_OUT.write_text(report, encoding="utf-8")
    print(report)

    assert len(prs.slides) <= 30, "Exceeded 30 slides!"
    assert not empty_slides, f"Empty slides: {empty_slides}"
    assert not missing_notes, f"Missing notes: {missing_notes}"
    assert not forbidden_hits, f"Forbidden terms found: {forbidden_hits}"
    print("ALL AUTOMATED VALIDATION CHECKS PASSED!")


if __name__ == "__main__":
    main()
