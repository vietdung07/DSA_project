# -*- coding: utf-8 -*-
"""
Build the academic defense presentation (22 slides) for:
  XÂY DỰNG HỆ THỐNG QUẢN LÝ KHÁCH SẠN MỘT CƠ SỞ BẰNG C++ (DSA_project)

Reuses the official HUST PowerPoint template directly (Slide Master, Slide
Layouts, theme, backgrounds, HUST brand lockup) and creates 100% editable
native PowerPoint text, tables, shape diagrams, and data-backed charts.
"""

from __future__ import annotations

import argparse
import csv
import os
import re
import zipfile
from pathlib import Path
from typing import Iterable, List, Optional, Sequence, Tuple

from lxml import etree
from pptx import Presentation
from pptx.chart.data import CategoryChartData, XyChartData
from pptx.dml.color import RGBColor
from pptx.enum.chart import XL_CHART_TYPE, XL_LEGEND_POSITION, XL_MARKER_STYLE
from pptx.enum.shapes import MSO_CONNECTOR, MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.oxml.ns import qn
from pptx.util import Inches, Pt


# =============================================================================
# PATHS & DESIGN TOKENS (Sampled directly from HUST PPTX template)
# =============================================================================

DEFAULT_TEMPLATE = (
    r"C:\Users\admin\.gemini\antigravity\brain\305020c8-a166-4487-94d8-d65f17c96294"
    r"\.user_uploaded\media_1797175752929_92b0d987.pptx"
)
REPO_ROOT = Path(r"D:\project")
PRES_ROOT = REPO_ROOT / "report" / "presentation"
ASSETS_DIR = PRES_ROOT / "assets"
TESTS_DIR = REPO_ROOT / "report" / "tests"
OUTPUT_PPTX = PRES_ROOT / "main.pptx"

# Brand & Academic Technical Palette
CRIMSON = RGBColor(0xC0, 0x20, 0x34)       # Exact template header crimson
CRIMSON_DARK = RGBColor(0x92, 0x14, 0x24)  # Deep crimson for emphasis
CRIMSON_SOFT = RGBColor(0xFD, 0xF2, 0xF4)  # Subtle crimson card tint
AMBER = RGBColor(0xE5, 0x9C, 0x0A)         # Exact template amber bar
AMBER_DARK = RGBColor(0x9A, 0x62, 0x00)    # High-contrast amber text
AMBER_SOFT = RGBColor(0xFE, 0xF8, 0xEC)    # Soft warm tint
NAVY = RGBColor(0x1E, 0x3A, 0x5F)          # Technical C++ / AVL steel navy
NAVY_SOFT = RGBColor(0xF0, 0xF5, 0xFA)     # Soft navy tint
TEAL = RGBColor(0x1B, 0x6B, 0x50)          # Positive / PASS / O(log n)
TEAL_SOFT = RGBColor(0xEC, 0xF7, 0xF2)     # Soft green tint
INK = RGBColor(0x1E, 0x29, 0x3B)           # Primary body ink
MUTED = RGBColor(0x5B, 0x67, 0x7A)         # Secondary muted slate
CARD_BG = RGBColor(0xF8, 0xFA, 0xFC)       # Neutral card fill
ZEBRA_BG = RGBColor(0xF4, 0xF6, 0xF9)      # Table alternating row
BORDER = RGBColor(0xCB, 0xD5, 0xE1)        # Hairline border
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
CODE_BG = RGBColor(0xF4, 0xF7, 0xFB)

FONT_SANS = "Calibri"
FONT_MONO = "Consolas"

FOOTER_TEXT = "Nhóm 3  |  Hệ thống Quản lý Khách sạn một cơ sở bằng C++ (CTDL & GT)"


# =============================================================================
# LOW-LEVEL PPTX HELPERS
# =============================================================================

def clear_existing_slides(prs: Presentation) -> None:
    """Remove all example slides from the loaded template while preserving layouts."""
    sldIdLst = prs.slides._sldIdLst
    for sldId in list(sldIdLst):
        rId = sldId.rId
        prs.part.drop_rel(rId)
        sldIdLst.remove(sldId)


def strip_all_placeholders(slide) -> None:
    """Remove inherited placeholder boxes so no empty 'Click to add text' ghost boxes appear."""
    for sp in list(slide.placeholders):
        el = sp._element
        el.getparent().remove(el)


def set_notes(slide, text: str) -> None:
    notes_slide = slide.notes_slide
    tf = notes_slide.notes_text_frame
    tf.text = text.strip()


def add_textbox(
    slide,
    x: float,
    y: float,
    w: float,
    h: float,
    text: str = "",
    *,
    font_name: str = FONT_SANS,
    font_size: float = 13,
    bold: bool = False,
    italic: bool = False,
    color: RGBColor = INK,
    align: PP_ALIGN = PP_ALIGN.LEFT,
    valign: MSO_ANCHOR = MSO_ANCHOR.TOP,
    margin: Tuple[float, float, float, float] = (0.04, 0.04, 0.02, 0.02),
):
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = valign
    tf.margin_left = Inches(margin[0])
    tf.margin_right = Inches(margin[1])
    tf.margin_top = Inches(margin[2])
    tf.margin_bottom = Inches(margin[3])
    if text:
        p = tf.paragraphs[0]
        p.alignment = align
        r = p.add_run()
        r.text = text
        r.font.name = font_name
        r.font.size = Pt(font_size)
        r.font.bold = bold
        r.font.italic = italic
        r.font.color.rgb = color
    return tb


def add_rich_paragraphs(
    tf,
    items: Sequence[Sequence[Tuple[str, dict]]],
    *,
    default_size: float = 12.5,
    default_color: RGBColor = INK,
    space_after: float = 4,
    line_spacing: float = 1.15,
    bullet: Optional[str] = None,
    bullet_color: RGBColor = CRIMSON,
    skip_first_bullet: bool = False,
    align: PP_ALIGN = PP_ALIGN.LEFT,
) -> None:
    """Populate a text_frame with rich multi-run paragraphs."""
    for idx, runs in enumerate(items):
        p = tf.paragraphs[0] if idx == 0 else tf.add_paragraph()
        p.alignment = align
        p.space_after = Pt(space_after)
        p.line_spacing = line_spacing
        if bullet and not (skip_first_bullet and idx == 0):
            br = p.add_run()
            br.text = bullet + " "
            br.font.name = FONT_SANS
            br.font.size = Pt(default_size)
            br.font.bold = True
            br.font.color.rgb = bullet_color
        for txt, opts in runs:
            r = p.add_run()
            r.text = txt
            r.font.name = opts.get("font", FONT_SANS)
            r.font.size = Pt(opts.get("size", default_size))
            r.font.bold = opts.get("bold", False)
            r.font.italic = opts.get("italic", False)
            r.font.color.rgb = opts.get("color", default_color)


def add_card(
    slide,
    x: float,
    y: float,
    w: float,
    h: float,
    *,
    fill: RGBColor = CARD_BG,
    border_color: Optional[RGBColor] = BORDER,
    border_pt: float = 0.85,
    rounded: bool = True,
    accent_bar_color: Optional[RGBColor] = None,
    accent_side: str = "top",
    accent_thickness: float = 0.06,
):
    use_round = rounded and (accent_bar_color is None)
    shape_type = MSO_SHAPE.ROUNDED_RECTANGLE if use_round else MSO_SHAPE.RECTANGLE
    shp = slide.shapes.add_shape(shape_type, Inches(x), Inches(y), Inches(w), Inches(h))
    if use_round:
        try:
            shp.adjustments[0] = 0.04
        except Exception:
            pass
    shp.fill.solid()
    shp.fill.fore_color.rgb = fill
    if border_color is not None:
        shp.line.color.rgb = border_color
        shp.line.width = Pt(border_pt)
    else:
        shp.line.fill.background()
    shp.shadow.inherit = False

    if accent_bar_color is not None:
        if accent_side == "top":
            bar = slide.shapes.add_shape(
                MSO_SHAPE.RECTANGLE, Inches(x), Inches(y), Inches(w), Inches(accent_thickness)
            )
        else:
            bar = slide.shapes.add_shape(
                MSO_SHAPE.RECTANGLE, Inches(x), Inches(y), Inches(accent_thickness), Inches(h)
            )
        bar.fill.solid()
        bar.fill.fore_color.rgb = accent_bar_color
        bar.line.fill.background()
        bar.shadow.inherit = False
    return shp


def add_badge(
    slide,
    x: float,
    y: float,
    w: float,
    h: float,
    text: str,
    *,
    fill: RGBColor = CRIMSON,
    color: RGBColor = WHITE,
    font_size: float = 11,
    font_name: str = FONT_SANS,
    bold: bool = True,
):
    shp = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(x), Inches(y), Inches(w), Inches(h))
    try:
        shp.adjustments[0] = 0.28
    except Exception:
        pass
    shp.fill.solid()
    shp.fill.fore_color.rgb = fill
    shp.line.fill.background()
    shp.shadow.inherit = False
    tf = shp.text_frame
    tf.word_wrap = False
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    tf.margin_left = tf.margin_right = Inches(0.05)
    tf.margin_top = tf.margin_bottom = Inches(0.01)
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = text
    r.font.name = font_name
    r.font.size = Pt(font_size)
    r.font.bold = bold
    r.font.color.rgb = color
    return shp


def add_arrow_connector(
    slide,
    x1: float,
    y1: float,
    x2: float,
    y2: float,
    *,
    color: RGBColor = CRIMSON,
    width_pt: float = 1.6,
    head_end: bool = True,
    head_start: bool = False,
):
    conn = slide.shapes.add_connector(
        MSO_CONNECTOR.STRAIGHT, Inches(x1), Inches(y1), Inches(x2), Inches(y2)
    )
    conn.line.color.rgb = color
    conn.line.width = Pt(width_pt)
    ln = conn.line._get_or_add_ln()
    if head_end:
        tailEnd = etree.SubElement(ln, qn("a:tailEnd"))
        tailEnd.set("type", "triangle")
        tailEnd.set("w", "med")
        tailEnd.set("len", "med")
    if head_start:
        headEnd = etree.SubElement(ln, qn("a:headEnd"))
        headEnd.set("type", "triangle")
        headEnd.set("w", "med")
        headEnd.set("len", "med")
    conn.shadow.inherit = False
    return conn


def add_node_circle(
    slide,
    cx: float,
    cy: float,
    r: float,
    text: str,
    *,
    fill: RGBColor = NAVY,
    border: RGBColor = NAVY,
    text_color: RGBColor = WHITE,
    font_size: float = 10.5,
    sublabel: Optional[str] = None,
    sublabel_color: RGBColor = CRIMSON,
    sublabel_side: str = "right",
):
    ov = slide.shapes.add_shape(
        MSO_SHAPE.OVAL, Inches(cx - r), Inches(cy - r), Inches(2 * r), Inches(2 * r)
    )
    ov.fill.solid()
    ov.fill.fore_color.rgb = fill
    ov.line.color.rgb = border
    ov.line.width = Pt(1.4)
    ov.shadow.inherit = False
    tf = ov.text_frame
    tf.word_wrap = False
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    tf.margin_left = tf.margin_right = tf.margin_top = tf.margin_bottom = Inches(0.01)
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    run = p.add_run()
    run.text = text
    run.font.name = FONT_MONO
    run.font.size = Pt(font_size)
    run.font.bold = True
    run.font.color.rgb = text_color
    if sublabel:
        if sublabel_side == "left":
            sx = cx - r - 0.56
            al = PP_ALIGN.RIGHT
        else:
            sx = cx + r - 0.02
            al = PP_ALIGN.LEFT
        add_textbox(
            slide,
            sx,
            cy - r - 0.12,
            0.56,
            0.22,
            sublabel,
            font_name=FONT_MONO,
            font_size=8.5,
            bold=True,
            color=sublabel_color,
            align=al,
            margin=(0.01, 0.01, 0.0, 0.0),
        )
    return ov


def set_cell_borders(cell, color_hex: str = "CBD5E1", width_emu: str = "6350") -> None:
    tcPr = cell._tc.get_or_add_tcPr()
    for edge in ("lnL", "lnR", "lnT", "lnB"):
        for old in tcPr.findall(qn(f"a:{edge}")):
            tcPr.remove(old)
        ln = etree.SubElement(tcPr, qn(f"a:{edge}"), w=width_emu, cap="flat", cmpd="sng", algn="ctr")
        solid = etree.SubElement(ln, qn("a:solidFill"))
        etree.SubElement(solid, qn("a:srgbClr"), val=color_hex)


def add_styled_table(
    slide,
    x: float,
    y: float,
    w: float,
    h: float,
    headers: Sequence[str],
    rows: Sequence[Sequence[str]],
    col_widths: Sequence[float],
    *,
    header_fill: RGBColor = CRIMSON,
    font_size: float = 10.5,
    header_size: float = 11.0,
    mono_cols: Sequence[int] = (),
    bold_cols: Sequence[int] = (),
    center_cols: Sequence[int] = (),
    pass_col: Optional[int] = None,
    row_heights: Optional[Sequence[float]] = None,
):
    tbl_shape = slide.shapes.add_table(
        len(rows) + 1, len(headers), Inches(x), Inches(y), Inches(w), Inches(h)
    )
    tbl = tbl_shape.table
    tbl.first_row = True
    tbl.horz_banding = False

    for ci, cw in enumerate(col_widths):
        tbl.columns[ci].width = Inches(cw)

    if row_heights:
        for ri, rh in enumerate(row_heights):
            tbl.rows[ri].height = Inches(rh)

    # Header row
    for ci, htext in enumerate(headers):
        cell = tbl.cell(0, ci)
        cell.fill.solid()
        cell.fill.fore_color.rgb = header_fill
        cell.vertical_anchor = MSO_ANCHOR.MIDDLE
        cell.margin_left = Inches(0.07)
        cell.margin_right = Inches(0.07)
        cell.margin_top = Inches(0.04)
        cell.margin_bottom = Inches(0.04)
        set_cell_borders(cell, "FFFFFF", "6350")
        p = cell.text_frame.paragraphs[0]
        p.alignment = PP_ALIGN.CENTER if ci in center_cols else PP_ALIGN.LEFT
        r = p.add_run()
        r.text = htext
        r.font.name = FONT_SANS
        r.font.size = Pt(header_size)
        r.font.bold = True
        r.font.color.rgb = WHITE

    # Data rows
    for ri, row in enumerate(rows):
        bg = WHITE if ri % 2 == 0 else ZEBRA_BG
        for ci, val in enumerate(row):
            cell = tbl.cell(ri + 1, ci)
            cell.fill.solid()
            if pass_col is not None and ci == pass_col and val.upper() == "PASS":
                cell.fill.fore_color.rgb = TEAL_SOFT
            else:
                cell.fill.fore_color.rgb = bg
            cell.vertical_anchor = MSO_ANCHOR.MIDDLE
            cell.margin_left = Inches(0.07)
            cell.margin_right = Inches(0.07)
            cell.margin_top = Inches(0.035)
            cell.margin_bottom = Inches(0.035)
            set_cell_borders(cell, "CBD5E1", "6350")
            p = cell.text_frame.paragraphs[0]
            p.alignment = PP_ALIGN.CENTER if ci in center_cols else PP_ALIGN.LEFT
            p.line_spacing = 1.08
            r = p.add_run()
            r.text = val
            r.font.name = FONT_MONO if ci in mono_cols else FONT_SANS
            r.font.size = Pt(font_size - 0.5 if ci in mono_cols else font_size)
            if pass_col is not None and ci == pass_col and val.upper() == "PASS":
                r.font.bold = True
                r.font.color.rgb = TEAL
            else:
                r.font.bold = ci in bold_cols
                r.font.color.rgb = NAVY if ci in mono_cols else INK
    return tbl_shape


# =============================================================================
# TEMPLATE SLIDE CHROME BUILDERS
# =============================================================================

def new_twobar_slide(prs: Presentation, section_title: str, takeaway_title: str, page_num: int):
    """
    Layout 6 (slideLayouts[5], image7.png):
      Crimson header bar (0..0.69") + Amber sub-header bar (0.83..1.21")
      + HUST wordmark bottom-left + crimson rule at y=7.03".
      Safe content canvas: x=0.32..9.68" (9.36"), y=1.34..6.84" (5.50").
    """
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    strip_all_placeholders(slide)
    add_textbox(
        slide, 0.30, 0.11, 9.40, 0.48, section_title,
        font_size=22, bold=True, color=WHITE, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.04, 0.04, 0.0, 0.0),
    )
    add_textbox(
        slide, 0.30, 0.84, 9.40, 0.36, takeaway_title,
        font_size=15.5, bold=True, color=WHITE, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.04, 0.04, 0.0, 0.0),
    )
    add_textbox(
        slide, 1.56, 7.08, 7.20, 0.30, FOOTER_TEXT,
        font_size=9.5, color=MUTED, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.02, 0.02, 0.0, 0.0),
    )
    add_textbox(
        slide, 8.95, 7.06, 0.80, 0.32, str(page_num),
        font_size=11.5, bold=True, color=CRIMSON, align=PP_ALIGN.RIGHT, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.02, 0.02, 0.0, 0.0),
    )
    return slide


def new_wide_slide(prs: Presentation, header_title: str, page_num: int, section_tag: str = ""):
    """
    Layout 5 (slideLayouts[4], image6.png):
      Crimson header bar (0..0.69") + Thin amber accent rule (0.83..0.89")
      + HUST wordmark bottom-left + crimson rule at y=7.03".
      Extra-tall content canvas: x=0.32..9.68" (9.36"), y=0.98..6.84" (5.86").
    """
    slide = prs.slides.add_slide(prs.slide_layouts[4])
    strip_all_placeholders(slide)
    if section_tag:
        add_textbox(
            slide, 0.30, 0.04, 9.40, 0.22, section_tag.upper(),
            font_size=9.5, bold=True, color=RGBColor(0xFF, 0xDF, 0xA8),
            margin=(0.04, 0.04, 0.0, 0.0),
        )
        add_textbox(
            slide, 0.30, 0.24, 9.40, 0.42, header_title,
            font_size=19.5, bold=True, color=WHITE, valign=MSO_ANCHOR.MIDDLE,
            margin=(0.04, 0.04, 0.0, 0.0),
        )
    else:
        add_textbox(
            slide, 0.30, 0.11, 9.40, 0.48, header_title,
            font_size=21, bold=True, color=WHITE, valign=MSO_ANCHOR.MIDDLE,
            margin=(0.04, 0.04, 0.0, 0.0),
        )
    add_textbox(
        slide, 1.56, 7.08, 7.20, 0.30, FOOTER_TEXT,
        font_size=9.5, color=MUTED, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.02, 0.02, 0.0, 0.0),
    )
    add_textbox(
        slide, 8.95, 7.06, 0.80, 0.32, str(page_num),
        font_size=11.5, bold=True, color=CRIMSON, align=PP_ALIGN.RIGHT, valign=MSO_ANCHOR.MIDDLE,
        margin=(0.02, 0.02, 0.0, 0.0),
    )
    return slide


def new_sidebar_slide(prs: Presentation, title: str, page_num: Optional[int] = None, is_thankyou: bool = False):
    """
    Layout 4 (slideLayouts[3]) or Layout 9 (slideLayouts[8]), both using image5.png:
      Left HUST crimson sidebar (0..3.64"), clean white right canvas (3.88..9.72").
    """
    layout_idx = 8 if is_thankyou else 3
    slide = prs.slides.add_slide(prs.slide_layouts[layout_idx])
    strip_all_placeholders(slide)
    if title and not is_thankyou:
        add_textbox(
            slide, 3.88, 0.34, 5.82, 0.56, title,
            font_size=24, bold=True, color=CRIMSON, valign=MSO_ANCHOR.MIDDLE,
            margin=(0.02, 0.02, 0.0, 0.0),
        )
        # Thin amber underline
        bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(3.90), Inches(0.92), Inches(1.45), Inches(0.055))
        bar.fill.solid()
        bar.fill.fore_color.rgb = AMBER
        bar.line.fill.background()
        bar.shadow.inherit = False
    if page_num is not None:
        add_textbox(
            slide, 8.95, 7.06, 0.80, 0.32, str(page_num),
            font_size=11.5, bold=True, color=CRIMSON, align=PP_ALIGN.RIGHT, valign=MSO_ANCHOR.MIDDLE,
            margin=(0.02, 0.02, 0.0, 0.0),
        )
    return slide


# =============================================================================
# CSV BENCHMARK LOADER (100% real data from report/tests/*.csv)
# =============================================================================

def load_csv_dicts(path: Path) -> List[dict]:
    with path.open("r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def style_xy_chart(
    chart,
    title: str,
    x_title: str,
    y_title: str,
    series_colors: Sequence[RGBColor],
    dashed_indices: Sequence[int] = (),
    x_max: Optional[float] = None,
):
    chart.has_title = True
    chart.chart_title.text_frame.text = title
    for p in chart.chart_title.text_frame.paragraphs:
        p.font.name = FONT_SANS
        p.font.size = Pt(12.2)
        p.font.bold = True
        p.font.color.rgb = NAVY

    chart.has_legend = True
    chart.legend.position = XL_LEGEND_POSITION.BOTTOM
    chart.legend.include_in_layout = False
    chart.legend.font.name = FONT_SANS
    chart.legend.font.size = Pt(9.2)
    chart.legend.font.color.rgb = INK

    # Category / Value X axis
    cat_axis = chart.category_axis
    cat_axis.minimum_scale = 0.0
    if x_max is not None:
        cat_axis.maximum_scale = x_max
    cat_axis.has_title = True
    cat_axis.axis_title.text_frame.text = x_title
    cat_axis.axis_title.text_frame.paragraphs[0].font.name = FONT_SANS
    cat_axis.axis_title.text_frame.paragraphs[0].font.size = Pt(9.5)
    cat_axis.axis_title.text_frame.paragraphs[0].font.color.rgb = MUTED
    cat_axis.tick_labels.font.name = FONT_SANS
    cat_axis.tick_labels.font.size = Pt(9)
    cat_axis.tick_labels.font.color.rgb = MUTED
    cat_axis.has_major_gridlines = False

    val_axis = chart.value_axis
    val_axis.has_title = True
    val_axis.axis_title.text_frame.text = y_title
    val_axis.axis_title.text_frame.paragraphs[0].font.name = FONT_SANS
    val_axis.axis_title.text_frame.paragraphs[0].font.size = Pt(9.5)
    val_axis.axis_title.text_frame.paragraphs[0].font.color.rgb = MUTED
    val_axis.tick_labels.font.name = FONT_SANS
    val_axis.tick_labels.font.size = Pt(9)
    val_axis.tick_labels.font.color.rgb = MUTED
    val_axis.has_major_gridlines = True
    val_axis.major_gridlines.format.line.color.rgb = RGBColor(0xE2, 0xE8, 0xF0)

    markers = [
        XL_MARKER_STYLE.CIRCLE,
        XL_MARKER_STYLE.SQUARE,
        XL_MARKER_STYLE.DIAMOND,
        XL_MARKER_STYLE.TRIANGLE,
    ]
    for idx, ser in enumerate(chart.series):
        clr = series_colors[idx % len(series_colors)]
        ser.format.line.color.rgb = clr
        ser.format.line.width = Pt(2.1)
        if idx in dashed_indices:
            ln = ser.format.line._get_or_add_ln()
            for old in ln.findall(qn("a:prstDash")):
                ln.remove(old)
            etree.SubElement(ln, qn("a:prstDash"), val="dash")
        ser.marker.style = markers[idx % len(markers)]
        ser.marker.size = 6
        ser.marker.format.fill.solid()
        ser.marker.format.fill.fore_color.rgb = clr
        ser.marker.format.line.color.rgb = WHITE


# =============================================================================
# SLIDE BUILDERS (22 SLIDES)
# =============================================================================

def build_slide_01_cover(prs: Presentation) -> None:
    """Slide 1: Official HUST Cover (Layout 2, image3.png)."""
    slide = prs.slides.add_slide(prs.slide_layouts[1])
    strip_all_placeholders(slide)

    # HUST horizontal lockup top-left (same placement as template Slide 2)
    lockup = ASSETS_DIR / "hust_lockup.png"
    if lockup.exists():
        slide.shapes.add_picture(str(lockup), Inches(0.45), Inches(0.38), width=Inches(2.45))

    # Faculty & Course badge
    add_badge(
        slide, 0.45, 1.38, 3.85, 0.34,
        "KHOA TOÁN - TIN  •  CẤU TRÚC DỮ LIỆU & GIẢI THUẬT",
        fill=CRIMSON, color=WHITE, font_size=10.5,
    )

    # Main Project Title (kept cleanly left of crimson dots)
    tb = add_textbox(slide, 0.43, 1.84, 6.75, 1.40)
    add_rich_paragraphs(
        tb.text_frame,
        [
            [("XÂY DỰNG HỆ THỐNG", {"size": 28, "bold": True, "color": CRIMSON})],
            [("QUẢN LÝ KHÁCH SẠN", {"size": 31, "bold": True, "color": CRIMSON})],
            [("MỘT CƠ SỞ BẰNG C++", {"size": 20, "bold": True, "color": NAVY})],
        ],
        space_after=2,
        line_spacing=1.08,
    )

    # Amber accent bar under title
    bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.47), Inches(3.38), Inches(2.10), Inches(0.06))
    bar.fill.solid()
    bar.fill.fore_color.rgb = AMBER
    bar.line.fill.background()
    bar.shadow.inherit = False

    # Metadata & Aligned Member Table on clean subtle card (zero overlap with crimson dots)
    add_card(
        slide, 0.45, 3.60, 5.75, 2.75,
        fill=WHITE, border_color=BORDER, border_pt=0.9, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.07,
    )

    meta_tb = add_textbox(slide, 0.62, 3.68, 5.45, 0.72)
    add_rich_paragraphs(
        meta_tb.text_frame,
        [
            [("Giảng viên hướng dẫn:  ", {"size": 12.5, "bold": True, "color": NAVY}),
             ("Đặng Hữu Tú", {"size": 12.5, "bold": True, "color": INK})],
            [("Nhóm thực hiện:  ", {"size": 12.5, "bold": True, "color": NAVY}),
             ("Nhóm 3", {"size": 12.5, "bold": True, "color": CRIMSON}),
             ("    |    ", {"size": 11.5, "color": BORDER}),
             ("Năm học:  ", {"size": 12.5, "bold": True, "color": NAVY}),
             ("2025–2026", {"size": 12.5, "color": INK})],
        ],
        space_after=4,
    )

    # Aligned member table (Name + Student ID)
    add_styled_table(
        slide, 0.64, 4.44, 5.38, 1.76,
        headers=["Thành viên thực hiện", "Mã số sinh viên"],
        rows=[
            ["Nguyễn Bá Việt Dũng", "202518596"],
            ["Nguyễn Nhật Nguyên", "202518680"],
            ["Ngô Thắng Nhật Minh", "202518664"],
            ["Đàm Đức Hải", "202518608"],
        ],
        col_widths=[3.48, 1.90],
        header_fill=NAVY,
        font_size=11.0,
        header_size=10.5,
        mono_cols=(1,),
        center_cols=(1,),
        row_heights=[0.32, 0.34, 0.34, 0.34, 0.34],
    )

    # Date stamp bottom-center-left above slogan
    add_textbox(
        slide, 0.45, 6.42, 4.00, 0.30, "Hà Nội, tháng 12 năm 2026  •  Repo: DSA_project",
        font_size=10.5, italic=True, color=MUTED,
    )

    set_notes(
        slide,
        "Luận điểm mở đầu: Xin chào thầy Đặng Hữu Tú và các bạn. Đại diện Nhóm 3 (Khoa Toán - Tin, ĐHBKHN), "
        "chúng em xin trình bày đồ án môn Cấu trúc dữ liệu và Giải thuật với đề tài Xây dựng Hệ thống Quản lý "
        "Khách sạn một cơ sở bằng C++17 (DSA_project).\n"
        "Điểm nhấn: Toàn bộ 3 cấu trúc dữ liệu cốt lõi đều do nhóm tự thiết kế và cài đặt bằng C++ Template, "
        "kèm phân tích độ phức tạp bám sát mã nguồn và kiểm chứng thực nghiệm đến 100.000 phần tử.",
    )


def build_slide_02_agenda(prs: Presentation) -> None:
    """Slide 2: Presentation Roadmap (Layout 4, Crimson Left HUST Sidebar)."""
    slide = new_sidebar_slide(prs, "Nội dung trình bày", page_num=2)

    items = [
        ("01", "Giới thiệu & Phạm vi bài toán",
         "Bối cảnh, thách thức kỹ thuật, mục tiêu và 6 nhóm nghiệp vụ trọng tâm."),
        ("02", "Chương 1: Bài toán & Giải pháp kiến trúc",
         "Kiến trúc 4 tầng, vòng đời nghiệp vụ, lưu trữ 8 tệp và nguyên tắc chọn CTDL."),
        ("03", "Chương 2: Thiết kế 3 cấu trúc dữ liệu lõi",
         "SingleLinkedList<T>, AvlTree<T> và PriorityQueue<T, Compare> (AVL nội bộ)."),
        ("04", "Chương 3: Phân tích độ phức tạp thuật toán",
         "Phân tích các hàm hỗ trợ, 8 chức năng menu chính và nhận diện điểm nghẽn."),
        ("05", "Chương 4: Kiểm thử, Benchmark & Kết luận",
         "9/9 ca kiểm thử tích hợp, đo hiệu năng tới 100.000 phần tử và hướng cải tiến."),
    ]

    y = 1.24
    for num, heading, desc in items:
        add_card(
            slide, 3.90, y, 5.76, 1.00,
            fill=CARD_BG, border_color=BORDER, rounded=True,
            accent_bar_color=CRIMSON if num in ("03", "04") else NAVY,
            accent_side="left", accent_thickness=0.07,
        )
        add_badge(
            slide, 4.10, y + 0.25, 0.56, 0.48, num,
            fill=CRIMSON if num in ("03", "04") else NAVY,
            color=WHITE, font_size=14,
        )
        tb = add_textbox(slide, 4.78, y + 0.11, 4.76, 0.80)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(heading, {"size": 14, "bold": True, "color": INK})],
                [(desc, {"size": 11.5, "color": MUTED})],
            ],
            space_after=2,
        )
        y += 1.13

    set_notes(
        slide,
        "Luận điểm chính: Bài thuyết trình gồm 5 phần xuyên suốt theo logic từ bài toán đến triển khai và kiểm chứng.\n"
        "Trọng tâm thời lượng: Nhóm sẽ dành phần lớn thời gian cho Chương 2 (3 CTDL tự cài đặt) và Chương 3–4 "
        "(phân tích Big-O trực tiếp từ mã nguồn kết hợp đối chiếu thực nghiệm).",
    )


def build_slide_03_problem_goals(prs: Presentation) -> None:
    """Slide 3: Problem context, 3 technical challenges, and engineering goals."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 1. GIỚI THIỆU ĐỀ TÀI",
        "Bài toán vận hành khách sạn một cơ sở đặt ra 3 thách thức cốt lõi về CTDL & GT",
        page_num=3,
    )

    # Left column: 3 Technical Challenges
    add_textbox(
        slide, 0.34, 1.38, 4.60, 0.34, "3 thách thức kỹ thuật cần giải quyết",
        font_size=15, bold=True, color=CRIMSON,
    )
    challenges = [
        ("1. Toàn vẹn khóa & chống xung đột lịch",
         "Không trùng cặp (Tầng, Số phòng), không trùng CCCD khách hàng và cấm trùng khoảng ngày nửa mở [checkIn, checkOut) trên cùng một phòng."),
        ("2. Hiệu năng tra cứu & xử lý ưu tiên",
         "Tra cứu Room, Booking và rút yêu cầu VIP ưu tiên cao nhất lặp lại liên tục; chọn sai CTDL sẽ đẩy chi phí lên bậc hai khi dữ liệu lớn."),
        ("3. Bền vững dữ liệu & tính nhất quán",
         "Khôi phục nguyên vẹn 8 tập thực thể qua các phiên chạy mà không đứt gãy tham chiếu khóa ngoại giữa Booking, Stay, Invoice và Payment."),
    ]
    y = 1.78
    for title, body in challenges:
        add_card(
            slide, 0.34, y, 4.55, 1.54,
            fill=CARD_BG, border_color=BORDER, rounded=True,
            accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.06,
        )
        tb = add_textbox(slide, 0.50, y + 0.10, 4.30, 1.36)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(title, {"size": 13.5, "bold": True, "color": NAVY})],
                [(body, {"size": 11.8, "color": INK})],
            ],
            space_after=4,
            line_spacing=1.15,
        )
        y += 1.67

    # Right column: Objectives & Design Principles
    add_textbox(
        slide, 5.14, 1.38, 4.52, 0.34, "Mục tiêu & nguyên tắc triển khai",
        font_size=15, bold=True, color=NAVY,
    )
    add_card(
        slide, 5.14, 1.78, 4.52, 3.30,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=1.0, rounded=True,
        accent_bar_color=NAVY, accent_side="top", accent_thickness=0.08,
    )
    goal_tb = add_textbox(slide, 5.30, 1.98, 4.22, 3.00)
    add_rich_paragraphs(
        goal_tb.text_frame,
        [
            [("Tự cài đặt 100% CTDL lõi bằng C++17 Template: ", {"bold": True, "color": NAVY}),
             ("Xây dựng SingleLinkedList, AvlTree và PriorityQueue trong namespace structure; không thay thế bằng container STL.", {})],
            [("Gắn chặt CTDL với nghiệp vụ thực tế: ", {"bold": True, "color": NAVY}),
             ("Lựa chọn cấu trúc phù hợp đặc thù truy xuất của 6 nhóm nghiệp vụ khách sạn (không mở rộng sang quản lý nhân viên).", {})],
            [("Phân tích Big-O trung thực từ mã nguồn: ", {"bold": True, "color": NAVY}),
             ("Chỉ rõ cả ưu thế O(log n) lẫn các điểm nghẽn O(n), O(n²) còn tồn tại trong cài đặt hiện hành.", {})],
            [("Kiểm chứng đo đạc có thể tái lập: ", {"bold": True, "color": NAVY}),
             ("Bộ kiểm thử tự động 9 ca và benchmark quy mô đến 100.000 phần tử.", {})],
        ],
        default_size=12.0,
        space_after=7,
        line_spacing=1.15,
        bullet="▪",
        bullet_color=CRIMSON,
    )

    # Bottom-right tech stack callout
    add_card(
        slide, 5.14, 5.24, 4.52, 1.42,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
    )
    tech_tb = add_textbox(slide, 5.30, 5.34, 4.22, 1.24)
    add_rich_paragraphs(
        tech_tb.text_frame,
        [
            [("Cấu hình kỹ thuật xác minh từ CMakeLists.txt", {"size": 12.5, "bold": True, "color": AMBER_DARK})],
            [("• Ngôn ngữ: ", {"bold": True}), ("C++17 (", {}), ("CMAKE_CXX_EXTENSIONS OFF", {"font": FONT_MONO, "size": 11, "color": NAVY}), (")", {})],
            [("• Biên dịch: ", {"bold": True}), ("CMake + Ninja, GCC ", {}), ("-Wall -Wextra -Wpedantic", {"font": FONT_MONO, "size": 11, "color": NAVY})],
            [("• Lưu trữ: ", {"bold": True}), ("8 tệp văn bản thuần ", {}), ("data/*.txt", {"font": FONT_MONO, "size": 11, "color": NAVY}), (" qua ", {}), ("std::quoted", {"font": FONT_MONO, "size": 11, "color": NAVY})],
        ],
        default_size=11.5,
        space_after=3,
    )

    set_notes(
        slide,
        "Luận điểm chính: Bài toán quản lý khách sạn không chỉ là nhập/xuất CRUD đơn thuần mà đặt ra 3 bài toán kinh điển "
        "của môn CTDL & GT: bảo toàn khóa duy nhất, tối ưu tra cứu & hàng đợi ưu tiên, và duy trì nhất quán khóa ngoại.\n"
        "Nhấn mạnh: Toàn bộ tiêu chuẩn kỹ thuật trên slide được trích trực tiếp từ CMakeLists.txt và mã nguồn thực tế.",
    )


def build_slide_04_scope(prs: Presentation) -> None:
    """Slide 4: 6 Official Business Areas (2x3 visual card grid)."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 1. GIỚI THIỆU ĐỀ TÀI",
        "Phạm vi đồ án tập trung trọn vẹn vào 6 nhóm nghiệp vụ tương tác khách – khách sạn",
        page_num=4,
    )

    modules = [
        ("1. Quản lý khách hàng", "CustomerManagement.cpp", "SingleLinkedList<Customer>",
         "Thêm, sửa, ngừng hoạt động (giữ lịch sử), chặn trùng CCCD, tìm kiếm đa trường & xem lịch sử giao dịch."),
        ("2. Quản lý loại phòng", "RoomTypeManagement.cpp", "SingleLinkedList<RoomType>",
         "Quản lý danh mục loại phòng, sức chứa chuẩn, giá niêm yết cơ bản (BasePrice) và trạng thái kinh doanh."),
        ("3. Quản lý phòng", "RoomManagement.cpp", "AvlTree<Room>",
         "Định danh duy nhất theo (Floor, RoomNumber), kiểm tra tình trạng theo khoảng ngày và cập nhật trạng thái phòng."),
        ("4. Đặt phòng & Hàng đợi VIP", "BookingManagement + VIPBookingQueue", "AvlTree<Booking> + PriorityQueue",
         "Kiểm tra phòng trống, tạo/xác nhận/hủy/cọc/no-show booking; duyệt yêu cầu đặt phòng VIP theo ưu tiên 3 khóa."),
        ("5. Quản lý lưu trú", "StayManagement.cpp", "SingleLinkedList<Stay>",
         "Check-in nhiều khách (GuestIDs), gia hạn, chuyển phòng, check-out tự động lập hóa đơn và áp dụng tiền cọc."),
        ("6. Hóa đơn & Thanh toán", "InvoiceAndPayment.cpp", "SingleLinkedList<Invoice/Payment>",
         "Lập/sửa hóa đơn, ghi nhận thanh toán từng phần hoặc toàn phần, hoàn tiền liên kết giao dịch gốc và tính số dư."),
    ]

    card_w, card_h = 2.98, 2.34
    gap_x, gap_y = 0.21, 0.16
    start_x, start_y = 0.34, 1.40

    for idx, (title, src, ds, desc) in enumerate(modules):
        col = idx % 3
        row = idx // 3
        cx = start_x + col * (card_w + gap_x)
        cy = start_y + row * (card_h + gap_y)
        is_avl = "AvlTree" in ds
        accent = CRIMSON if is_avl else NAVY

        add_card(
            slide, cx, cy, card_w, card_h,
            fill=WHITE, border_color=BORDER, border_pt=1.0, rounded=True,
            accent_bar_color=accent, accent_side="top", accent_thickness=0.07,
        )
        add_textbox(
            slide, cx + 0.12, cy + 0.12, card_w - 0.24, 0.32, title,
            font_size=13.5, bold=True, color=accent,
        )
        add_badge(
            slide, cx + 0.12, cy + 0.48, card_w - 0.24, 0.27, ds,
            fill=CRIMSON_SOFT if is_avl else NAVY_SOFT,
            color=accent, font_size=9.5, font_name=FONT_MONO, bold=True,
        )
        add_textbox(
            slide, cx + 0.12, cy + 0.82, card_w - 0.24, 1.12, desc,
            font_size=11.1, color=INK,
        )
        add_textbox(
            slide, cx + 0.12, cy + 1.98, card_w - 0.24, 0.26, src,
            font_name=FONT_MONO, font_size=9.2, italic=True, color=MUTED,
        )

    # Bottom scope note strip (well clear of HUST bottom-left footer!)
    add_textbox(
        slide, 0.34, 6.38, 9.32, 0.30,
        "Ghi chú phạm vi: Đồ án tập trung vào vận hành khách sạn một cơ sở (6 nghiệp vụ cốt lõi xoay quanh khách hàng), không quản lý nhân viên.",
        font_size=10.5, italic=True, color=MUTED,
    )

    set_notes(
        slide,
        "Luận điểm chính: Hệ thống xoay quanh đúng 6 nhóm nghiệp vụ khép kín từ tiếp nhận khách hàng đến hoàn tất thanh toán.\n"
        "Điểm cần nhấn mạnh: Nhìn ngay trên 6 thẻ có thể thấy 2 mô-đun có màu nhấn đỏ (Quản lý phòng và Đặt phòng + Hàng đợi VIP) "
        "sử dụng cấu trúc cây cân bằng AvlTree và PriorityQueue vì tần suất tra cứu theo khóa và trích xuất ưu tiên cao nhất.",
    )


def build_slide_05_architecture(prs: Presentation) -> None:
    """Slide 5: 4-Layer Architecture Diagram (Wide canvas, native editable shapes)."""
    slide = new_wide_slide(
        prs,
        "Kiến trúc 4 tầng và luồng tương tác dữ liệu trong DSA_project",
        page_num=5,
        section_tag="Phần 2 — Chương 1: Bài toán và giải pháp",
    )

    # Left side (x=0.34..6.15): 4 stacked editable layer boxes with arrows
    lx, lw = 0.36, 5.75
    layers = [
        ("TẦNG 1: GIAO DIỆN DÒNG LỆNH (CLI)",
         "src/main.cpp  •  src/menu.cpp  •  include/ui/menu.hpp",
         "MainMenu() điều phối 6 menu nghiệp vụ; xác thực đầu vào qua ManagementHelpers.hpp.",
         CRIMSON, CRIMSON_SOFT),
        ("TẦNG 2: XỬ LÝ NGHIỆP VỤ (7 MÔ-ĐUN)",
         "Customer • RoomType • Room • Booking • VIPBookingQueue • Stay • InvoiceAndPayment",
         "Thực thi quy tắc miền: chống trùng lịch, sức chứa, vòng đời lưu trú, tính tiền & số dư.",
         NAVY, NAVY_SOFT),
        ("TẦNG 3: DỮ LIỆU DÙNG CHUNG & THƯ VIỆN CTDL TỰ CÀI ĐẶT",
         "SharedData (GetSharedData())  +  include/DSA/Structure/{AvlTree, SingleLinkedList, PriorityQueue}.hpp",
         "Lưu 8 tập thực thể trên RAM (2 AvlTree + 6 SingleLinkedList); PriorityQueue dùng cục bộ cho VIP.",
         TEAL, TEAL_SOFT),
        ("TẦNG 4: LƯU TRỮ BỀN VỮNG (PLAIN TEXT)",
         "src/Storage.cpp  ↔  8 tệp data/*.txt (customers, room_types, rooms, bookings, stays, invoices, payments, vip)",
         "Tuần tự hóa mỗi bản ghi một dòng bằng std::quoted; kiểm tra trùng khóa và khóa ngoại khi Load.",
         AMBER_DARK, AMBER_SOFT),
    ]

    ly = 1.08
    lh = 1.18
    gap = 0.28
    for idx, (title, files, desc, accent, bg) in enumerate(layers):
        add_card(
            slide, lx, ly, lw, lh,
            fill=bg, border_color=accent, border_pt=1.2, rounded=True,
            accent_bar_color=accent, accent_side="left", accent_thickness=0.10,
        )
        tb = add_textbox(slide, lx + 0.20, ly + 0.08, lw - 0.30, lh - 0.14)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(title, {"size": 12.2, "bold": True, "color": accent})],
                [(files, {"font": FONT_MONO, "size": 9.3, "bold": True, "color": INK})],
                [(desc, {"size": 10.8, "color": INK})],
            ],
            space_after=2,
            line_spacing=1.08,
        )
        if idx < len(layers) - 1:
            ax = lx + lw / 2
            add_arrow_connector(slide, ax, ly + lh + 0.04, ax, ly + lh + gap - 0.04, color=accent, width_pt=1.8, head_end=True, head_start=(idx == 2))
        ly += lh + gap

    # Right side (x=6.36..9.66): Key Architectural Highlights
    rx, rw = 6.36, 3.30
    add_card(
        slide, rx, 1.08, rw, 3.10,
        fill=WHITE, border_color=BORDER, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="top", accent_thickness=0.07,
    )
    rtb = add_textbox(slide, rx + 0.14, 1.24, rw - 0.28, 2.86)
    add_rich_paragraphs(
        rtb.text_frame,
        [
            [("Tổ chức mã nguồn phân tách rõ", {"size": 13.5, "bold": True, "color": CRIMSON})],
            [("Trạng thái tập trung: ", {"bold": True}), ("Hàm ", {}), ("GetSharedData()", {"font": FONT_MONO, "size": 10.5, "color": NAVY}), (" cung cấp một đối tượng ", {}), ("SharedData", {"font": FONT_MONO, "size": 10.5, "color": NAVY}), (" duy nhất cho mọi mô-đun.", {})],
            [("Tách giao diện & nghiệp vụ: ", {"bold": True}), ("Menu chỉ gọi hàm nghiệp vụ và ủy quyền lưu dữ liệu về ", {}), ("FinishMenuAction(true)", {"font": FONT_MONO, "size": 10.2, "color": NAVY}), (".", {})],
            [("Header-only DSA Templates: ", {"bold": True}), ("Mọi lớp trong ", {}), ("namespace structure", {"font": FONT_MONO, "size": 10.5, "color": NAVY}), (" đặt trong ", {}), (".hpp", {"font": FONT_MONO, "size": 10.5, "color": NAVY}), (" để tái sử dụng cho nhiều kiểu bản ghi.", {})],
        ],
        default_size=11.3,
        space_after=6,
        line_spacing=1.12,
        bullet="▸",
        bullet_color=CRIMSON,
        skip_first_bullet=True,
    )

    # Bottom-right: SharedData Container Map
    add_card(
        slide, rx, 4.36, rw, 2.28,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=1.0, rounded=True,
    )
    stb = add_textbox(slide, rx + 0.14, 4.46, rw - 0.28, 2.12)
    add_rich_paragraphs(
        stb.text_frame,
        [
            [("8 tập thực thể trong SharedData", {"size": 12.5, "bold": True, "color": NAVY})],
            [("AvlTree<T> (2 tập):", {"size": 11, "bold": True, "color": CRIMSON})],
            [("rooms, bookings", {"font": FONT_MONO, "size": 10.5, "color": INK})],
            [("SingleLinkedList<T> (6 tập):", {"size": 11, "bold": True, "color": NAVY})],
            [("customers, roomTypes, stays,\ninvoices, payments,\nvipBookingRequests", {"font": FONT_MONO, "size": 10.0, "color": INK})],
        ],
        space_after=3,
        line_spacing=1.10,
    )

    set_notes(
        slide,
        "Luận điểm chính: Hệ thống áp dụng kiến trúc 4 tầng gọn nhẹ, tách rõ giao diện CLI, xử lý quy tắc nghiệp vụ, "
        "tầng dữ liệu/CTDL trong bộ nhớ và tầng đọc/ghi tệp.\n"
        "Chi tiết kỹ thuật: Mọi mô-đun chia sẻ chung đối tượng SharedData qua singleton GetSharedData(), "
        "giúp kiểm tra ràng buộc chéo (như kiểm tra lịch đặt phòng khi nhận phòng hay trả phòng) nhanh và nhất quán.",
    )


def build_slide_06_lifecycle_persistence(prs: Presentation) -> None:
    """Slide 6: Core Hotel Business Flow & 3-Phase File Persistence."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 2. CHƯƠNG 1 — BÀI TOÁN VÀ GIẢI PHÁP",
        "Luồng nghiệp vụ khép kín trên RAM kết hợp đồng bộ tự động xuống 8 tệp dữ liệu",
        page_num=6,
    )

    # Section 1: 5-Stage Horizontal Business Lifecycle Diagram
    add_textbox(
        slide, 0.34, 1.38, 9.32, 0.32, "Luồng nghiệp vụ tiêu biểu từ tiếp nhận khách đến hoàn tất thanh toán",
        font_size=14, bold=True, color=NAVY,
    )

    stages = [
        ("1. Hồ sơ khách", "AddCustomer()", "Kiểm tra trùng CCCD\nLưu vào customers\n(SingleLinkedList)", NAVY),
        ("2. Đặt phòng / VIP", "CreateBooking()\nBuildQueue() VIP", "Kiểm tra trùng lịch\nAvlTree<Booking>\nPriorityQueue VIP", CRIMSON),
        ("3. Nhận phòng", "CheckIn()", "Tạo Stay (Active)\nGuestIDs (SLL)\nRoom -> Occupied", TEAL),
        ("4. Trả phòng", "CheckOut()", "Tính tiền phòng\nTự lập Invoice &\náp dụng tiền cọc", AMBER_DARK),
        ("5. Thanh toán", "RecordPayment()\nRefundPayment()", "Ghi Payment (Charge/\nRefund), cập nhật\nPartiallyPaid/Paid", NAVY),
    ]

    sx = 0.34
    sw = 1.68
    sgap = 0.24
    sy = 1.78
    sh = 2.16
    for idx, (stitle, func, detail, clr) in enumerate(stages):
        add_card(
            slide, sx, sy, sw, sh,
            fill=WHITE, border_color=clr, border_pt=1.1, rounded=True,
            accent_bar_color=clr, accent_side="top", accent_thickness=0.07,
        )
        tb = add_textbox(slide, sx + 0.08, sy + 0.14, sw - 0.16, sh - 0.20)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(stitle, {"size": 12.2, "bold": True, "color": clr})],
                [(func, {"font": FONT_MONO, "size": 9.3, "bold": True, "color": INK})],
                [(detail, {"size": 10.5, "color": MUTED})],
            ],
            space_after=4,
            line_spacing=1.12,
        )
        if idx < len(stages) - 1:
            add_arrow_connector(
                slide, sx + sw + 0.02, sy + sh / 2, sx + sw + sgap - 0.02, sy + sh / 2,
                color=CRIMSON, width_pt=1.8,
            )
        sx += sw + sgap

    # Section 2: 3-Phase Persistence Mechanism (Storage.cpp)
    add_textbox(
        slide, 0.34, 4.18, 9.32, 0.32, "Cơ chế đọc/ghi dữ liệu bền vững thực tế (src/main.cpp, src/menu.cpp, src/Storage.cpp)",
        font_size=14, bold=True, color=CRIMSON,
    )

    phases = [
        ("Thời điểm 1: Khởi động (main.cpp)",
         "storage.Load(sharedData, error)",
         "Nạp toàn bộ 8 tệp data/*.txt vào RAM; kiểm tra cú pháp từng dòng, khóa trùng và khóa ngoại. Nếu lỗi -> in thông báo và thoát mã 1.",
         NAVY, NAVY_SOFT),
        ("Thời điểm 2: Sau mỗi thao tác sửa (menu.cpp)",
         "FinishMenuAction(true) -> Save()",
         "Mọi tác vụ nghiệp vụ chạy trực tiếp trên CTDL trong bộ nhớ. Sau chức năng làm đổi trạng thái, hệ thống tự gọi storage.Save(...) xuống đĩa.",
         CRIMSON, CRIMSON_SOFT),
        ("Thời điểm 3: Thoát chương trình (main.cpp)",
         "storage.Save(sharedData, error)",
         "Ghi đồng bộ cuối phiên sau khi rời MainMenu(), bảo đảm trạng thái trên 8 tệp phẳng khớp tuyệt đối với phiên làm việc.",
         TEAL, TEAL_SOFT),
    ]

    px = 0.34
    pw = 2.98
    pgap = 0.21
    py = 4.56
    ph = 2.12
    for ptitle, pcode, pdesc, pclr, pbg in phases:
        add_card(
            slide, px, py, pw, ph,
            fill=pbg, border_color=pclr, border_pt=1.0, rounded=True,
            accent_bar_color=pclr, accent_side="left", accent_thickness=0.07,
        )
        tb = add_textbox(slide, px + 0.14, py + 0.10, pw - 0.24, ph - 0.16)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(ptitle, {"size": 11.8, "bold": True, "color": pclr})],
                [(pcode, {"font": FONT_MONO, "size": 9.8, "bold": True, "color": INK})],
                [(pdesc, {"size": 10.8, "color": INK})],
            ],
            space_after=4,
            line_spacing=1.12,
        )
        px += pw + pgap

    set_notes(
        slide,
        "Luận điểm chính: Vòng đời khách sạn kết nối liên tục 5 giai đoạn và mọi thay đổi đều được bảo vệ bền vững qua 3 chốt đọc/ghi.\n"
        "Chi tiết kỹ thuật: Storage.cpp tuần tự hóa các chuỗi có khoảng trắng bằng std::quoted và xác thực khóa ngoại ngay lúc Load "
        "(ví dụ: hóa đơn phải tham chiếu tới StayID có thật), ngăn dữ liệu hỏng lọt vào bộ nhớ.",
    )


def build_slide_07_storage_vs_processing(prs: Presentation) -> None:
    """Slide 7: Key DSA Principle — Storage DS vs On-Demand Processing DS (VIP Queue)."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 2. CHƯƠNG 1 — BÀI TOÁN VÀ GIẢI PHÁP",
        "Tách biệt CTDL lưu trữ lâu dài và CTDL xử lý nghiệp vụ giúp tối ưu theo ngữ cảnh",
        page_num=7,
    )

    # Top Principle Banner
    add_card(
        slide, 0.34, 1.38, 9.32, 0.72,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
        accent_bar_color=AMBER, accent_side="left", accent_thickness=0.08,
    )
    add_textbox(
        slide, 0.52, 1.44, 9.00, 0.60,
        "Nguyên tắc thiết kế: Không có một CTDL đơn lẻ nào tối ưu đồng thời cho tra cứu khóa, duyệt lọc đa tiêu chí, lưu tuần tự và lấy cực trị ưu tiên. "
        "Hệ thống tách riêng CTDL lưu trạng thái (SharedData) với CTDL xử lý tức thời khi cần.",
        font_size=12.0, bold=False, color=INK, valign=MSO_ANCHOR.MIDDLE,
    )

    # Left Box: Persistent Storage in SharedData
    add_card(
        slide, 0.34, 2.28, 3.90, 2.95,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=1.2, rounded=True,
        accent_bar_color=NAVY, accent_side="top", accent_thickness=0.08,
    )
    ltb = add_textbox(slide, 0.48, 2.44, 3.64, 2.70)
    add_rich_paragraphs(
        ltb.text_frame,
        [
            [("1. CTDL lưu trữ trong bộ nhớ (SharedData)", {"size": 13.0, "bold": True, "color": NAVY})],
            [("AvlTree<Room>, AvlTree<Booking>:", {"bold": True, "color": CRIMSON, "font": FONT_MONO, "size": 10.5})],
            [("Tra cứu trực tiếp theo khóa duy nhất ở hầu hết nghiệp vụ -> cần O(log n) & duyệt tăng dần.", {"size": 11.2})],
            [("SingleLinkedList<T> (6 tập):", {"bold": True, "color": NAVY, "font": FONT_MONO, "size": 10.5})],
            [("Lưu trọn vẹn lịch sử (kể cả Pending, Approved, Cancelled, Rejected), dễ duyệt lọc và ghi tệp.", {"size": 11.2})],
        ],
        space_after=4,
        line_spacing=1.12,
    )

    # Middle Transformation Arrow & Function Pill
    add_arrow_connector(slide, 4.30, 3.75, 5.42, 3.75, color=CRIMSON, width_pt=2.4)
    add_badge(
        slide, 4.30, 3.18, 1.12, 0.44, "BuildQueue()",
        fill=CRIMSON, color=WHITE, font_size=10.5, font_name=FONT_MONO,
    )
    add_textbox(
        slide, 4.22, 3.86, 1.28, 0.56, "Lọc Pending\nO(V+Vp log Vp)",
        font_name=FONT_MONO, font_size=8.8, bold=True, color=CRIMSON, align=PP_ALIGN.CENTER,
    )

    # Right Box: On-Demand Processing DS (VIPBookingQueue.cpp)
    add_card(
        slide, 5.48, 2.28, 4.18, 2.95,
        fill=CRIMSON_SOFT, border_color=CRIMSON, border_pt=1.2, rounded=True,
        accent_bar_color=CRIMSON, accent_side="top", accent_thickness=0.08,
    )
    rtb = add_textbox(slide, 5.62, 2.44, 3.92, 2.70)
    add_rich_paragraphs(
        rtb.text_frame,
        [
            [("2. CTDL xử lý nghiệp vụ (VIPBookingQueue.cpp)", {"size": 13.0, "bold": True, "color": CRIMSON})],
            [("PriorityQueue<QueueEntry> (cục bộ):", {"bold": True, "color": CRIMSON, "font": FONT_MONO, "size": 10.5})],
            [("• Khởi tạo tức thời từ ", {}), ("data.vipBookingRequests", {"font": FONT_MONO, "size": 10, "color": NAVY}), (" khi xem/duyệt hàng đợi VIP.", {})],
            [("• Phục vụ 3 hàm: ", {}), ("ViewNext", {"font": FONT_MONO, "size": 10, "color": NAVY}), (", ", {}), ("DisplayQueue", {"font": FONT_MONO, "size": 10, "color": NAVY}), (", ", {}), ("ProcessHighestPriorityRequest", {"font": FONT_MONO, "size": 10, "color": NAVY}), (".", {})],
            [("• Lợi ích: ", {"bold": True}), ("Tránh đồng bộ trạng thái dư thừa khi hủy/sửa yêu cầu, vẫn lấy cực trị trong O(1) và rút trong O(log Vp).", {})],
        ],
        default_size=11.2,
        space_after=4,
        line_spacing=1.12,
    )

    # Bottom Trade-off Strip
    add_card(
        slide, 0.34, 5.42, 9.32, 1.24,
        fill=CARD_BG, border_color=BORDER, border_pt=0.9, rounded=True,
    )
    btb = add_textbox(slide, 0.50, 5.50, 9.00, 1.10)
    add_rich_paragraphs(
        btb.text_frame,
        [
            [("Sự đánh đổi thiết kế (Trade-off) được kiểm chứng trong mã nguồn:", {"size": 12.2, "bold": True, "color": NAVY})],
            [("• Lưu VIP trong ", {}), ("SingleLinkedList", {"font": FONT_MONO, "size": 10.8, "color": NAVY}), (" giữ đầy đủ 4 trạng thái lịch sử mà không mất dữ liệu sau khi ", {}), ("pop()", {"font": FONT_MONO, "size": 10.8, "color": CRIMSON}), (".", {})],
            [("• Chuyển sang ", {}), ("PriorityQueue", {"font": FONT_MONO, "size": 10.8, "color": CRIMSON}), (" lúc xử lý giảm chi phí so với quét tuyến tính lặp lại O(V²) xuống O(V log V).", {})],
        ],
        default_size=11.3,
        space_after=3,
    )

    set_notes(
        slide,
        "Luận điểm chính: Slide này giải thích một tư duy thiết kế quan trọng trong môn CTDL & GT: "
        "tách biệt CTDL phục vụ lưu trữ trạng thái bền vững với CTDL phục vụ xử lý thuật toán.\n"
        "Ví dụ thực tế trong src/VIPBookingQueue.cpp: Toàn bộ VIPBookingRequest lưu lâu dài ở SingleLinkedList "
        "để không mất lịch sử khi pop, còn khi xử lý thì BuildQueue() lọc các yêu cầu Pending sang PriorityQueue<QueueEntry>.",
    )


def build_slide_08_dsa_overview(prs: Presentation) -> None:
    """Slide 8: Chapter 2 Overview — C++17 Template + OOP + Master Usage Map."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 3. CHƯƠNG 2 — CÁC CẤU TRÚC DỮ LIỆU ĐƯỢC TRIỂN KHAI",
        "Ba cấu trúc dữ liệu lõi tự cài đặt bằng C++17 Template, đóng gói OOP và Rule of Five",
        page_num=8,
    )

    # Top 3 Engineering Pillars
    pillars = [
        ("C++17 Template (.hpp)",
         "Lớp tổng quát trong namespace structure; định nghĩa trọn trong tệp tiêu đề giúp tái sử dụng cho 8 kiểu thực thể.",
         NAVY),
        ("Đóng gói OOP chặt chẽ",
         "Ẩn struct Node, con trỏ (head, root, topNode) và phép quay trong private; duyệt an toàn qua lambda traverse/inorder.",
         CRIMSON),
        ("Quản lý bộ nhớ (Rule of Five)",
         "Đầy đủ copy/move constructor, copy/move assignment (an toàn ngoại lệ) và destructor giải phóng toàn bộ nút động.",
         TEAL),
    ]
    px = 0.34
    pw = 2.98
    for title, desc, clr in pillars:
        add_card(
            slide, px, 1.38, pw, 1.36,
            fill=CARD_BG, border_color=clr, border_pt=1.0, rounded=True,
            accent_bar_color=clr, accent_side="top", accent_thickness=0.06,
        )
        tb = add_textbox(slide, px + 0.12, 1.50, pw - 0.24, 1.18)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(title, {"size": 12.5, "bold": True, "color": clr})],
                [(desc, {"size": 10.8, "color": INK})],
            ],
            space_after=3,
            line_spacing=1.10,
        )
        px += pw + 0.21

    # Master Mapping Table (ONLY the 3 actually used structures!)
    add_styled_table(
        slide, 0.34, 2.92, 9.32, 2.86,
        headers=["Cấu trúc dữ liệu tự cài đặt", "Cài đặt nội bộ", "Instance thực tế trong 6 nghiệp vụ", "Vai trò chính"],
        rows=[
            [
                "SingleLinkedList<T>\n(SingleLinkedList.hpp)",
                "Con trỏ head + bộ đếm cap\n(không có tail)",
                "customers, roomTypes, stays, invoices, payments, vipBookingRequests, Stay::GuestIDs",
                "Lưu tuần tự lịch sử, bảo toàn địa chỉ con trỏ bản ghi, duyệt lọc đa trường",
            ],
            [
                "AvlTree<T>\n(AvlTree.hpp)",
                "Cây BST tự cân bằng |bf|≤1,\n4 phép quay LL/RR/LR/RL",
                "SharedData::rooms (AvlTree<Room>),\nSharedData::bookings (AvlTree<Booking>)",
                "Bảo đảm duy nhất khóa phòng & booking, tra cứu O(log n), duyệt tăng dần",
            ],
            [
                "PriorityQueue<T, C>\n(PriorityQueue.hpp)",
                "Cây AVL nội bộ trực tiếp\n+ con trỏ cực trị topNode",
                "PriorityQueue<QueueEntry> cục bộ\ntrong src/VIPBookingQueue.cpp",
                "Xếp hạng & rút yêu cầu đặt phòng VIP ưu tiên cao nhất (top O(1), pop O(log n))",
            ],
        ],
        col_widths=[2.05, 2.00, 2.75, 2.52],
        header_fill=CRIMSON,
        font_size=10.3,
        header_size=10.8,
        mono_cols=(0,),
        row_heights=[0.40, 0.82, 0.82, 0.82],
    )

    # Transparency note on STL usage (Requirement II.3!)
    add_card(
        slide, 0.34, 5.92, 9.32, 0.78,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=0.9, rounded=True,
    )
    ntb = add_textbox(slide, 0.48, 5.98, 9.04, 0.66)
    add_rich_paragraphs(
        ntb.text_frame,
        [
            [("Minh bạch về thư viện chuẩn (STL): ", {"size": 11.2, "bold": True, "color": NAVY}),
             ("Cả 3 container lưu trữ trên đều tự cài đặt hoàn toàn bằng con trỏ nút động, không bọc ", {"size": 11.2}),
             ("std::vector / std::list / std::set / std::priority_queue", {"font": FONT_MONO, "size": 10.2, "color": CRIMSON}),
             (". Thư viện chuẩn chỉ dùng cho kiểu nền và tiện ích (", {"size": 11.2}),
             ("std::string, std::less<T>, std::max, std::quoted", {"font": FONT_MONO, "size": 10.2, "color": NAVY}),
             (").", {"size": 11.2})],
        ],
        space_after=0,
        line_spacing=1.12,
    )

    set_notes(
        slide,
        "Luận điểm chính: Trong phạm vi 6 nghiệp vụ chính, hệ thống sử dụng đúng 3 cấu trúc dữ liệu tự cài đặt.\n"
        "Nhấn mạnh tính chính xác: Nhóm chỉ trình bày các cấu trúc thực sự có vai trò trong 6 nghiệp vụ "
        "(không đưa các cấu trúc không được gọi vào bài thuyết trình), và nêu rõ phần nào tự cài đặt 100% "
        "so với các tiện ích chuẩn như std::string hay bộ so sánh mặc định std::less<T>.",
    )


def build_slide_09_sll(prs: Presentation) -> None:
    """Slide 9: SingleLinkedList<T> diagram, instances, and real complexity."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 3. CHƯƠNG 2 — CẤU TRÚC DỮ LIỆU TỰ CÀI ĐẶT",
        "SingleLinkedList<T>: Lưu trữ tuần tự, giữ ổn định địa chỉ nút — đánh đổi pushBack O(n)",
        page_num=9,
    )

    # Top Diagram Card: Pointer Chain (editable native shapes!)
    add_card(
        slide, 0.34, 1.38, 9.32, 1.88,
        fill=WHITE, border_color=BORDER, border_pt=1.0, rounded=True,
    )
    add_textbox(
        slide, 0.50, 1.44, 6.26, 0.28,
        "Tổ chức bộ nhớ trong SingleLinkedList.hpp — struct Node { T data; Node *next; }",
        font_size=11.0, bold=True, color=NAVY,
    )
    add_badge(
        slide, 6.90, 1.44, 2.58, 0.28, "Chỉ có head & cap — KHÔNG có tail",
        fill=CRIMSON_SOFT, color=CRIMSON, font_size=9.8,
    )

    # head pointer badge
    add_badge(slide, 0.54, 2.02, 0.88, 0.44, "head", fill=CRIMSON, color=WHITE, font_size=11.5, font_name=FONT_MONO)
    add_arrow_connector(slide, 1.44, 2.24, 1.84, 2.24, color=CRIMSON, width_pt=1.8)

    # 3 linked nodes
    node_data = [("Node 0", "Customer #1"), ("Node 1", "Customer #2"), ("Node n-1", "Customer #n")]
    nx = 1.88
    for idx, (ntag, ndata) in enumerate(node_data):
        # Data box
        add_card(slide, nx, 1.92, 1.36, 0.66, fill=NAVY_SOFT, border_color=NAVY, border_pt=1.2, rounded=False)
        tb = add_textbox(slide, nx + 0.04, 1.95, 1.28, 0.60)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(ntag, {"font": FONT_MONO, "size": 9.5, "bold": True, "color": NAVY})],
                [(ndata, {"size": 10.5, "color": INK})],
            ],
            space_after=1, align=PP_ALIGN.CENTER,
        )
        # Next pointer box
        add_card(slide, nx + 1.36, 1.92, 0.46, 0.66, fill=AMBER_SOFT, border_color=NAVY, border_pt=1.2, rounded=False)
        add_textbox(
            slide, nx + 1.36, 2.06, 0.46, 0.36, "next",
            font_name=FONT_MONO, font_size=8.8, bold=True, color=AMBER_DARK, align=PP_ALIGN.CENTER,
        )
        if idx < 2:
            add_arrow_connector(slide, nx + 1.84, 2.24, nx + 2.26, 2.24, color=NAVY, width_pt=1.6)
            if idx == 1:
                add_textbox(slide, nx + 1.88, 1.92, 0.36, 0.28, "...", font_size=13, bold=True, color=MUTED, align=PP_ALIGN.CENTER)
        else:
            add_arrow_connector(slide, nx + 1.84, 2.24, nx + 2.22, 2.24, color=CRIMSON, width_pt=1.6)
            add_badge(slide, nx + 2.26, 2.04, 0.86, 0.40, "nullptr", fill=MUTED, color=WHITE, font_size=10, font_name=FONT_MONO)
        nx += 2.30

    # Bottom annotation inside diagram card
    add_textbox(
        slide, 0.54, 2.74, 8.95, 0.42,
        "pushBack(data) ủy quyền về insert(cap, data) -> gọi nodeAt(cap - 1) duyệt từ head nên tốn O(n).  "
        "Ngược lại, pushFront / popFront / front / size / empty đều là O(1).",
        font_size=10.8, italic=True, color=MUTED,
    )

    # Bottom Left: Instances & Why chosen
    add_card(
        slide, 0.34, 3.44, 4.70, 3.24,
        fill=CARD_BG, border_color=BORDER, rounded=True,
        accent_bar_color=NAVY, accent_side="top", accent_thickness=0.07,
    )
    ltb = add_textbox(slide, 0.48, 3.60, 4.44, 2.98)
    add_rich_paragraphs(
        ltb.text_frame,
        [
            [("Ứng dụng thực tế & lý do lựa chọn", {"size": 13.5, "bold": True, "color": NAVY})],
            [("6 tập trong SharedData: ", {"bold": True}), ("customers, roomTypes, stays, invoices, payments, vipBookingRequests.", {"font": FONT_MONO, "size": 10.3, "color": NAVY})],
            [("2 danh sách cục bộ: ", {"bold": True}), ("Stay::GuestIDs", {"font": FONT_MONO, "size": 10.3, "color": NAVY}), (" và kết quả tạm ", {}), ("SingleLinkedList<RoomKey>", {"font": FONT_MONO, "size": 10.3, "color": NAVY}), (" trong ", {}), ("AvailableRooms", {"font": FONT_MONO, "size": 10.3, "color": NAVY}), (".", {})],
            [("Ổn định con trỏ bản ghi: ", {"bold": True}), ("Các nút cấp phát độc lập không bị di dời vùng nhớ khi chèn thêm -> hàm ", {}), ("FindCustomer / FindStay / FindInvoice", {"font": FONT_MONO, "size": 10.0, "color": CRIMSON}), (" trả về con trỏ cập nhật tại chỗ an toàn.", {})],
            [("Duyệt linh hoạt: ", {"bold": True}), ("Hàm template ", {}), ("traverse(Func)", {"font": FONT_MONO, "size": 10.3, "color": NAVY}), (" nhận lambda lọc đa tiêu chí không lộ con trỏ nút.", {})],
        ],
        default_size=11.3,
        space_after=5,
        line_spacing=1.12,
        bullet="▪",
        bullet_color=NAVY,
        skip_first_bullet=True,
    )

    # Bottom Right: Operations Complexity Table
    add_styled_table(
        slide, 5.24, 3.44, 4.42, 3.24,
        headers=["Thao tác", "Độ phức tạp", "Ghi chú từ mã nguồn"],
        rows=[
            ["pushFront / popFront", "O(1)", "Thao tác trực tiếp tại head"],
            ["front / size / empty", "O(1)", "Đọc head và biến đếm cap"],
            ["pushBack / popBack", "O(n)", "Gọi nodeAt(cap-1) do thiếu tail"],
            ["insert(i) / remove(i)", "O(n)", "Duyệt tuyến tính tới i-1"],
            ["at(i) / back()", "O(n)", "Ném std::out_of_range khi lỗi"],
            ["search / traverse / clear", "O(n)", "Đi tuần tự từ head tới nullptr"],
        ],
        col_widths=[1.55, 0.85, 2.02],
        header_fill=NAVY,
        font_size=10.2,
        header_size=10.5,
        mono_cols=(0, 1),
        center_cols=(1,),
        row_heights=[0.38, 0.46, 0.46, 0.46, 0.48, 0.48, 0.52],
    )

    set_notes(
        slide,
        "Luận điểm chính: SingleLinkedList<T> là cấu trúc lưu trữ chính cho 6 tập thực thể tuần tự nhờ khả năng giữ cố định địa chỉ "
        "bản ghi trên heap.\n"
        "Điểm trung thực quan trọng: Cài đặt thực tế chỉ giữ head và cap, KHÔNG có con trỏ tail, nên pushBack ủy quyền về insert(cap, data) "
        "và mất O(n). Nhóm phản ánh đúng thực tế này cả ở Chương 3 và đo thực nghiệm Chương 4.",
    )


def build_slide_10_avl(prs: Presentation) -> None:
    """Slide 10: AvlTree<T> — Diagram, Real rebalance() code, Room & Booking usage."""
    slide = new_wide_slide(
        prs,
        "AvlTree<T>: Tra cứu khóa duy nhất O(log n) cho Phòng & Đặt phòng",
        page_num=10,
        section_tag="Phần 3 — Chương 2: Cấu trúc dữ liệu tự cài đặt",
    )

    # Left-Top: Editable AVL Tree Visual Diagram
    add_card(
        slide, 0.34, 1.04, 4.66, 2.74,
        fill=WHITE, border_color=BORDER, border_pt=1.0, rounded=True,
    )
    add_textbox(
        slide, 0.48, 1.10, 4.40, 0.28,
        "Bất biến AVL: |bf(u)| = |h(L) − h(R)| ≤ 1  ⇒  h < 1.44 log₂(n + 2)",
        font_size=10.8, bold=True, color=CRIMSON,
    )
    # Edges (draw BEFORE circles so circles sit cleanly on top)
    pts = {
        "root": (2.55, 1.76),
        "L":    (1.48, 2.48),
        "R":    (3.62, 2.48),
        "LL":   (0.95, 3.24),
        "LR":   (2.00, 3.24),
        "RR":   (4.15, 3.24),
    }
    for a, b in [("root", "L"), ("root", "R"), ("L", "LL"), ("L", "LR"), ("R", "RR")]:
        add_arrow_connector(slide, pts[a][0], pts[a][1], pts[b][0], pts[b][1], color=NAVY, width_pt=1.4, head_end=False)

    add_node_circle(slide, *pts["root"], 0.27, "2-201", fill=CRIMSON, border=CRIMSON_DARK, font_size=9.5, sublabel="bf=0", sublabel_color=TEAL)
    add_node_circle(slide, *pts["L"],    0.27, "1-102", fill=NAVY, border=NAVY, font_size=9.5, sublabel="bf=0", sublabel_color=TEAL, sublabel_side="left")
    add_node_circle(slide, *pts["R"],    0.27, "3-301", fill=NAVY, border=NAVY, font_size=9.5, sublabel="bf=-1", sublabel_color=AMBER_DARK)
    add_node_circle(slide, *pts["LL"],   0.25, "1-101", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=9.0)
    add_node_circle(slide, *pts["LR"],   0.25, "1-105", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=9.0)
    add_node_circle(slide, *pts["RR"],   0.25, "3-305", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=9.0)

    add_textbox(
        slide, 0.48, 3.50, 4.40, 0.24,
        "Ví dụ AvlTree<Room>: sắp tự nhiên theo cặp khóa (Floor, RoomNumber)",
        font_size=9.5, italic=True, color=MUTED, align=PP_ALIGN.CENTER,
    )

    # Left-Bottom: Real code snippet from include/DSA/Structure/AvlTree.hpp
    add_card(
        slide, 0.34, 3.92, 4.66, 2.86,
        fill=CODE_BG, border_color=NAVY, border_pt=0.9, rounded=True,
        accent_bar_color=NAVY, accent_side="top", accent_thickness=0.06,
    )
    add_textbox(
        slide, 0.46, 4.02, 4.42, 0.26, "AvlTree<T>::rebalance(Node *node) — AvlTree.hpp",
        font_name=FONT_MONO, font_size=9.8, bold=True, color=NAVY,
    )
    code_str = (
        "updateHeight(node);\n"
        "int balance = getBalanceFactor(node);\n"
        "if (balance > 1) {\n"
        "    if (getBalanceFactor(node->left) < 0)\n"
        "        node->left = rotateLeft(node->left);   // LR\n"
        "    return rotateRight(node);                  // LL\n"
        "}\n"
        "if (balance < -1) {\n"
        "    if (getBalanceFactor(node->right) > 0)\n"
        "        node->right = rotateRight(node->right); // RL\n"
        "    return rotateLeft(node);                    // RR\n"
        "}\n"
        "return node;"
    )
    add_textbox(
        slide, 0.46, 4.28, 4.44, 2.46, code_str,
        font_name=FONT_MONO, font_size=8.8, color=INK,
        margin=(0.04, 0.04, 0.02, 0.02),
    )

    # Right Side: Instances, Why AVL beats BST, Complexity
    add_card(
        slide, 5.20, 1.04, 4.46, 2.38,
        fill=CRIMSON_SOFT, border_color=CRIMSON, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.08,
    )
    r1 = add_textbox(slide, 5.38, 1.14, 4.18, 2.22)
    add_rich_paragraphs(
        r1.text_frame,
        [
            [("Hai instance trọng yếu trong SharedData", {"size": 13.5, "bold": True, "color": CRIMSON})],
            [("1. SharedData::rooms (", {"bold": True}), ("AvlTree<Room>", {"font": FONT_MONO, "size": 10.5, "color": NAVY, "bold": True}), ("):", {"bold": True})],
            [("Room::operator< so sánh (Floor, RoomNumber); FindRoom() trả về Room* để cập nhật trạng thái Occupied/Available tại chỗ.", {"size": 11.0})],
            [("2. SharedData::bookings (", {"bold": True}), ("AvlTree<Booking>", {"font": FONT_MONO, "size": 10.5, "color": NAVY, "bold": True}), ("):", {"bold": True})],
            [("Booking::operator< so sánh mã ID; insert bỏ qua khóa trùng, inorder xuất đúng thứ tự mã tăng dần.", {"size": 11.0})],
        ],
        default_size=11.5,
        space_after=4,
        line_spacing=1.12,
    )

    add_card(
        slide, 5.20, 3.58, 4.46, 1.56,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
    )
    r2 = add_textbox(slide, 5.34, 3.66, 4.20, 1.42)
    add_rich_paragraphs(
        r2.text_frame,
        [
            [("Vì sao bắt buộc dùng AVL thay cho BST thường?", {"size": 12.5, "bold": True, "color": AMBER_DARK})],
            [("Mã đặt phòng sinh tăng dần liên tục: ", {"size": 11.2}),
             ("BK-20261213-0001, 0002, 0003…", {"font": FONT_MONO, "size": 10.2, "bold": True, "color": CRIMSON})],
            [("Đây chính là trường hợp xấu nhất làm BST thường suy biến thành danh sách liên kết O(n). Cây AVL tự quay giữ chiều cao O(log n) ở mọi tình huống.", {"size": 11.2})],
        ],
        space_after=4,
        line_spacing=1.12,
    )

    # Compact complexity pills at bottom-right
    add_styled_table(
        slide, 5.20, 5.30, 4.46, 1.48,
        headers=["Thao tác AvlTree<T>", "Worst-case", "Cài đặt"],
        rows=[
            ["insert / remove", "O(log n)", "Đệ quy + rebalance()"],
            ["find / contains", "O(log n)", "Vòng lặp while (không đệ quy)"],
            ["inorder / clear", "O(n)", "Duyệt theo thứ tự khóa tăng"],
        ],
        col_widths=[1.55, 0.95, 1.96],
        header_fill=NAVY,
        font_size=10.2,
        header_size=10.5,
        mono_cols=(0, 1),
        center_cols=(1,),
        row_heights=[0.36, 0.37, 0.37, 0.38],
    )

    set_notes(
        slide,
        "Luận điểm chính: AvlTree<T> giải quyết trực tiếp bài toán tra cứu nhanh và tránh suy biến cây khi mã booking tăng dần.\n"
        "Chi tiết kỹ thuật: Hàm search() được viết dạng vòng lặp while không đệ quy để giảm overhead ngăn xếp; "
        "hàm find() trả về con trỏ T* cho phép cập nhật các trường không phải khóa (như trạng thái phòng) ngay tại chỗ.",
    )


def build_slide_11_priority_queue(prs: Presentation) -> None:
    """Slide 11: PriorityQueue<T, Compare> — Direct Internal AVL + topNode pointer."""
    slide = new_wide_slide(
        prs,
        "PriorityQueue<T, Compare>: Cây AVL nội bộ kèm con trỏ cực trị topNode",
        page_num=11,
        section_tag="Phần 3 — Chương 2: Cấu trúc dữ liệu tự cài đặt",
    )

    # Left: Editable Left-Priority AVL Tree Diagram with topNode highlight
    add_card(
        slide, 0.34, 1.04, 4.86, 3.68,
        fill=WHITE, border_color=BORDER, border_pt=1.0, rounded=True,
    )
    add_textbox(
        slide, 0.48, 1.10, 4.62, 0.42,
        "Cài trực tiếp trong PriorityQueue.hpp (độc lập với AvlTree.hpp)\n"
        "Quy ước: comp(node->data, val) đúng ⇒ ưu tiên cao đặt nhánh TRÁI",
        font_size=9.8, bold=True, color=NAVY,
    )

    # Tree edges
    pq_pts = {
        "root": (2.92, 2.02),
        "L":    (1.96, 2.86),
        "R":    (3.96, 2.86),
        "LL":   (1.30, 3.74),
        "LR":   (2.56, 3.74),
        "RR":   (4.52, 3.74),
    }
    for a, b in [("root", "L"), ("root", "R"), ("L", "LL"), ("L", "LR"), ("R", "RR")]:
        clr = CRIMSON if (a, b) in (("root", "L"), ("L", "LL")) else NAVY
        w = 2.0 if clr == CRIMSON else 1.3
        add_arrow_connector(slide, pq_pts[a][0], pq_pts[a][1], pq_pts[b][0], pq_pts[b][1], color=clr, width_pt=w, head_end=False)

    add_node_circle(slide, *pq_pts["root"], 0.30, "P2\n12-10", fill=NAVY, border=NAVY, font_size=8.5)
    add_node_circle(slide, *pq_pts["L"],    0.30, "P1\n12-11", fill=NAVY, border=NAVY, font_size=8.5)
    add_node_circle(slide, *pq_pts["R"],    0.30, "P3\n12-09", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=8.5)
    add_node_circle(slide, *pq_pts["LL"],   0.32, "P1\n12-08", fill=CRIMSON, border=CRIMSON_DARK, text_color=WHITE, font_size=8.8)
    add_node_circle(slide, *pq_pts["LR"],   0.28, "P2\n12-08", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=8.3)
    add_node_circle(slide, *pq_pts["RR"],   0.28, "P3\n12-12", fill=NAVY_SOFT, border=NAVY, text_color=NAVY, font_size=8.3)

    # root & topNode pointer callouts (clean separation with arrow)
    add_badge(slide, 1.34, 1.88, 0.78, 0.28, "root", fill=NAVY, color=WHITE, font_size=9.5, font_name=FONT_MONO)
    add_arrow_connector(slide, 2.14, 2.02, 2.58, 2.02, color=NAVY, width_pt=1.6)
    add_badge(slide, 0.46, 4.24, 1.56, 0.34, "topNode -> O(1)", fill=TEAL, color=WHITE, font_size=10.2, font_name=FONT_MONO)
    add_arrow_connector(slide, 1.24, 4.22, 1.28, 4.08, color=TEAL, width_pt=2.0)

    add_textbox(
        slide, 2.16, 4.24, 2.94, 0.42,
        "Biên trái (đỏ): removeMin(root) xóa nút\ntrái nhất với 0 phép so sánh -> O(log n)",
        font_size=9.5, italic=True, color=CRIMSON,
    )

    # Left-Bottom: QueueEntry 3-key comparison from VIPBookingQueue.cpp
    add_card(
        slide, 0.34, 4.86, 4.86, 1.92,
        fill=CODE_BG, border_color=CRIMSON, border_pt=0.9, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.07,
    )
    qtb = add_textbox(slide, 0.50, 4.94, 4.62, 1.78)
    add_rich_paragraphs(
        qtb.text_frame,
        [
            [("Thứ tự ưu tiên 3 cấp trong QueueEntry (VIPBookingQueue.cpp)", {"size": 11.2, "bold": True, "color": CRIMSON})],
            [("1. Priority nhỏ hơn ưu tiên hơn  (Mức 1 > Mức 2 > Mức 3)\n"
              "2. Cùng mức -> RequestDate sớm hơn được xử lý trước\n"
              "3. Cùng ngày -> Mã ID nhỏ hơn đứng trước (khóa duy nhất)", {"size": 10.6, "color": INK})],
            [("operator< đảo ngược để tương thích std::less<QueueEntry>", {"font": FONT_MONO, "size": 9.3, "italic": True, "color": NAVY})],
        ],
        space_after=4,
        line_spacing=1.12,
    )

    # Right Side: Internal Mechanics & Complexity Highlights
    cards = [
        ("top() — O(1) với 0 phép so sánh",
         "Trả về trực tiếp topNode->data. Vì phép quay AVL chỉ đổi liên kết con trỏ mà không di dời địa chỉ nút, topNode luôn hợp lệ sau mọi phép quay.",
         TEAL, TEAL_SOFT),
        ("push(value) — O(log n)",
         "insertNode() đặt khóa ưu tiên cao hơn sang nhánh trái, rebalance() khôi phục |bf| ≤ 1, cập nhật topNode trong O(1) nếu nút mới ưu tiên hơn.",
         NAVY, NAVY_SOFT),
        ("pop() — O(log n), không cần so sánh khóa",
         "removeMin(root) đi thẳng dọc biên trái, nâng nhánh phải của nút trái nhất, cân bằng lại dọc đường về gốc rồi cập nhật topNode = findMin(root).",
         CRIMSON, CRIMSON_SOFT),
        ("In theo thứ tự ưu tiên & An toàn bộ nhớ",
         "print() duyệt trung thứ tự trái -> gốc -> phải xuất đúng từ ưu tiên cao đến thấp. Copy/move constructor dùng cloneNode() chống rò rỉ khi ngoại lệ.",
         AMBER_DARK, AMBER_SOFT),
    ]
    cy = 1.04
    for title, desc, clr, bg in cards:
        add_card(
            slide, 5.40, cy, 4.26, 1.32,
            fill=bg, border_color=clr, border_pt=1.0, rounded=True,
            accent_bar_color=clr, accent_side="left", accent_thickness=0.07,
        )
        tb = add_textbox(slide, 5.56, cy + 0.08, 4.02, 1.18)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(title, {"size": 12.2, "bold": True, "color": clr})],
                [(desc, {"size": 10.6, "color": INK})],
            ],
            space_after=3,
            line_spacing=1.10,
        )
        cy += 1.46

    set_notes(
        slide,
        "Luận điểm chính: PriorityQueue<T, Compare> là điểm nhấn cài đặt đặc biệt của nhóm: thay vì danh sách tuyến tính O(n) "
        "hay bọc thư viện, lớp tự cài đặt trực tiếp cây AVL nội bộ với nhánh trái giữ phần tử ưu tiên cao hơn.\n"
        "Điểm kỹ thuật đáng chú ý cho hội đồng: Do phép quay AVL chỉ đổi con trỏ left/right chứ không cấp phát lại nút, "
        "con trỏ cực trị topNode luôn giữ nguyên hợp lệ, giúp top() đạt O(1) tuyệt đối và removeMin() không tốn phép so sánh nào.",
    )


def build_slide_12_dsa_summary(prs: Presentation) -> None:
    """Slide 12: Summary Comparison Table of all 3 DSA Structures."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 3. CHƯƠNG 2 — TỔNG HỢP CẤU TRÚC DỮ LIỆU",
        "Đối chiếu độ phức tạp trường hợp xấu nhất và sự phù hợp nghiệp vụ của 3 CTDL",
        page_num=12,
    )

    add_styled_table(
        slide, 0.34, 1.44, 9.32, 3.20,
        headers=["Cấu trúc dữ liệu", "Thêm", "Xóa", "Tìm kiếm", "Truy cập / Duyệt", "Nghiệp vụ sử dụng & Đặc thù"],
        rows=[
            [
                "SingleLinkedList<T>",
                "O(1) đầu\nO(n) cuối",
                "O(1) đầu\nO(n) cuối",
                "O(n)",
                "O(1) front\nO(n) at / trav",
                "Customer, RoomType, Stay, Invoice, Payment, VIP (lưu trữ) — chỉ có head, không có tail",
            ],
            [
                "AvlTree<T>",
                "O(log n)",
                "O(log n)",
                "O(log n)",
                "O(n) inorder\nO(1) size",
                "Room (Floor, RoomNumber) & Booking (ID) — tự cân bằng |bf| ≤ 1, tránh suy biến",
            ],
            [
                "PriorityQueue<T, C>",
                "O(log n)\n(push)",
                "O(log n)\n(pop)",
                "—",
                "O(1) top\nO(n) print",
                "VIPBookingQueue (QueueEntry) — cây AVL nội bộ trực tiếp + con trỏ topNode",
            ],
        ],
        col_widths=[1.80, 0.98, 0.98, 0.92, 1.34, 3.30],
        header_fill=CRIMSON,
        font_size=10.5,
        header_size=10.8,
        mono_cols=(0, 1, 2, 3, 4),
        center_cols=(1, 2, 3, 4),
        row_heights=[0.42, 0.92, 0.92, 0.94],
    )

    # Bottom 2 takeaway cards
    add_card(
        slide, 0.34, 4.90, 4.54, 1.76,
        fill=TEAL_SOFT, border_color=TEAL, border_pt=1.0, rounded=True,
        accent_bar_color=TEAL, accent_side="left", accent_thickness=0.07,
    )
    t1 = add_textbox(slide, 0.50, 5.00, 4.28, 1.58)
    add_rich_paragraphs(
        t1.text_frame,
        [
            [("Lựa chọn đúng giúp triệt tiêu điểm nghẽn tra cứu", {"size": 12.5, "bold": True, "color": TEAL})],
            [("Tra cứu Room, Booking (AvlTree) và trích xuất VIP ưu tiên cao nhất (PriorityQueue) đều đạt O(log n) hoặc O(1), giữ ổn định khi số bản ghi lên tới 100.000.", {"size": 11.2, "color": INK})],
        ],
        space_after=4,
    )

    add_card(
        slide, 5.12, 4.90, 4.54, 1.76,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
        accent_bar_color=AMBER, accent_side="left", accent_thickness=0.07,
    )
    t2 = add_textbox(slide, 5.28, 5.00, 4.28, 1.58)
    add_rich_paragraphs(
        t2.text_frame,
        [
            [("Hệ quả cần lưu ý sang Chương 3", {"size": 12.5, "bold": True, "color": AMBER_DARK})],
            [("Vì SingleLinkedList không lưu tail nên pushBack là O(n); đồng thời tra cứu theo khóa phụ hoặc sinh mã trên danh sách đơn đòi hỏi duyệt tuyến tính — sẽ tác động trực tiếp tới cận trên ở Chương 3.", {"size": 11.2, "color": INK})],
        ],
        space_after=4,
    )

    set_notes(
        slide,
        "Luận điểm chính: Bảng tổng hợp này là cầu nối trực tiếp từ Chương 2 sang Chương 3.\n"
        "Chuyển ý: Khi đã nắm chính xác độ phức tạp từng thao tác cơ bản trên 3 CTDL, tiếp theo nhóm sẽ phân tích "
        "độ phức tạp tổng hợp của các hàm hỗ trợ và 8 chức năng nghiệp vụ chính trên menu.",
    )


def build_slide_13_analysis_helpers(prs: Presentation) -> None:
    """Slide 13: Chapter 3 Conventions & Key Helper Functions Complexity."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 4. CHƯƠNG 3 — PHÂN TÍCH ĐỘ PHỨC TẠP THUẬT TOÁN",
        "Quy ước Big-O trường hợp xấu nhất và độ phức tạp 7 hàm hỗ trợ cốt lõi",
        page_num=13,
    )

    # Top compact conventions bar
    add_card(
        slide, 0.34, 1.36, 9.32, 0.86,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=0.9, rounded=True,
    )
    ctb = add_textbox(slide, 0.48, 1.42, 9.04, 0.74)
    add_rich_paragraphs(
        ctb.text_frame,
        [
            [("Biến kích thước: ", {"size": 11.2, "bold": True, "color": NAVY}),
             ("N (khách), T_r (loại phòng), R (phòng), B (booking), S (stay), G (khách/stay), I (hóa đơn), P (thanh toán), V / V_p (VIP / Pending).", {"size": 11.0, "color": INK})],
            [("Quy ước: ", {"size": 11.2, "bold": True, "color": CRIMSON}),
             ("Xét cận trên xấu nhất; thao tác ngày chuẩn YYYY-MM-DD và so sánh mã định danh cố định là O(1). ", {"size": 10.8, "color": INK}),
             ("Không phân tích Big-O cho Save/Load và hàm phụ trợ Save/Load.", {"size": 10.8, "bold": True, "color": CRIMSON})],
        ],
        space_after=3,
        line_spacing=1.10,
    )

    # Helper functions table (7 key helpers from Chapter 3 §3.2)
    add_styled_table(
        slide, 0.34, 2.36, 9.32, 4.38,
        headers=["Hàm hỗ trợ (mã nguồn)", "Chức năng chính", "CTDL / Cơ chế", "Worst-case Big-O"],
        rows=[
            ["FindCustomer(data, id)", "Tìm khách theo ID hoặc CCCD", "Duyệt trọn SingleLinkedList<Customer>", "O(N)"],
            ["FindRoom / FindBooking", "Tra cứu phòng (Floor,No) / booking ID", "AvlTree::find() vòng lặp while", "O(log R) / O(log B)"],
            ["FindStay / FindInvoice / FindPayment", "Tra cứu lượt lưu trú, hóa đơn, giao dịch", "Duyệt tuyến tính SingleLinkedList", "O(S) / O(I) / O(P)"],
            ["StayReservedUntil(data, stay)", "Xác định ngày kết thúc giữ phòng của stay", "Tra cứu booking qua AvlTree::find()", "O(log B)"],
            ["AvailableRooms(data, in, out, ...)", "Lọc toàn bộ phòng khả dụng không trùng lịch", "inorder(R) × (T_r + B + S log B) + pushBack", "O(R(T_r+B+S log B+R))"],
            ["NewBookingID vs New*ID (C/S/I/P)", "Sinh mã duy nhất theo ngày + STT tăng dần", "AvlTree::contains vs duyệt SLL cùng ngày", "O(B log B) vs O(X²)"],
            ["BuildQueue(data)", "Lọc VIP Pending sang PriorityQueue", "Duyệt V nút SLL + V_p lần push AVL", "O(V + V_p log V_p)"],
        ],
        col_widths=[2.40, 2.48, 2.54, 1.90],
        header_fill=CRIMSON,
        font_size=10.0,
        header_size=10.5,
        mono_cols=(0, 3),
        center_cols=(3,),
        row_heights=[0.38, 0.54, 0.54, 0.56, 0.56, 0.62, 0.60, 0.58],
    )

    set_notes(
        slide,
        "Luận điểm chính: Trước khi phân tích các chức năng lớn trên menu, cần xác định chính xác chi phí của 7 hàm hỗ trợ "
        "được gọi lặp đi lặp lại trong nhiều mô-đun.\n"
        "Chú ý: Theo đúng yêu cầu phạm vi, chương phân tích độ phức tạp không đưa vào Storage::Load/Save. "
        "Đặc biệt chú ý sự tương phản ở dòng 6: sinh mã booking trên AvlTree tốn O(B log B) xấu nhất, còn sinh mã trên SLL tốn O(X²).",
    )


def build_slide_14_booking_analysis(prs: Presentation) -> None:
    """Slide 14: Deep-dive Analysis of CheckRoomAvailability() & CreateBooking()."""
    slide = new_wide_slide(
        prs,
        "Phân tích CheckRoomAvailability() và CreateBooking() (BookingManagement.cpp)",
        page_num=14,
        section_tag="Phần 4 — Chương 3: Phân tích độ phức tạp thuật toán",
    )

    # Top Panel: AvailableRooms / CheckRoomAvailability decomposition
    add_card(
        slide, 0.34, 1.04, 9.32, 2.46,
        fill=WHITE, border_color=NAVY, border_pt=1.0, rounded=True,
        accent_bar_color=NAVY, accent_side="top", accent_thickness=0.07,
    )
    add_textbox(
        slide, 0.50, 1.16, 6.20, 0.30,
        "1. Hàm void CheckRoomAvailability()  —  lõi là AvailableRooms(...)",
        font_size=13.2, bold=True, color=NAVY,
    )
    add_badge(
        slide, 6.72, 1.15, 2.80, 0.32, "O(R(T_r + B + S log B + R))",
        fill=CRIMSON, color=WHITE, font_size=10.2, font_name=FONT_MONO,
    )

    # 3 step boxes inside top panel
    steps_avail = [
        ("T₁: Kiểm tra đầu vào", "Kiểm tra YYYY-MM-DD,\ncheckOut > checkIn,\nsức chứa ≥ 0", "O(1)", TEAL),
        ("T₂: AvailableRooms(...)", "Duyệt R phòng (inorder): kiểm giá O(T_r),\nquét B booking O(B), quét S stay × StayReservedUntil\nO(S log B) + pushBack k≤R vào SLL tốn Σi = O(R²)", "O(R(T_r+B+S log B+R))", CRIMSON),
        ("T₃: DisplayAvailableRooms", "Duyệt ≤ R khóa phòng kết quả;\nmỗi phòng gọi FindRoom O(log R)\nvà PriceForRoom O(T_r)", "O(R(log R + T_r))", NAVY),
    ]
    sx, sy = 0.50, 1.56
    widths = [2.05, 4.18, 2.45]
    for idx, (st, sd, sc, clr) in enumerate(steps_avail):
        w = widths[idx]
        add_card(slide, sx, sy, w, 1.78, fill=CARD_BG, border_color=clr, border_pt=0.9, rounded=True)
        tb = add_textbox(slide, sx + 0.08, sy + 0.06, w - 0.16, 1.32)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(st, {"size": 11.0, "bold": True, "color": clr})],
                [(sd, {"size": 9.9, "color": INK})],
            ],
            space_after=3, line_spacing=1.08,
        )
        add_badge(slide, sx + 0.08, sy + 1.42, w - 0.16, 0.28, sc, fill=clr, color=WHITE, font_size=9.5, font_name=FONT_MONO)
        if idx < 2:
            add_arrow_connector(slide, sx + w + 0.02, sy + 0.88, sx + w + 0.14, sy + 0.88, color=NAVY, width_pt=1.6)
        sx += w + 0.16

    # Bottom Panel: CreateBooking() 4-step pipeline
    add_card(
        slide, 0.34, 3.68, 9.32, 3.06,
        fill=WHITE, border_color=CRIMSON, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="top", accent_thickness=0.07,
    )
    add_textbox(
        slide, 0.50, 3.80, 5.20, 0.30,
        "2. Hàm void CreateBooking()  —  phân rã 4 thủ tục (T₁ → T₄)",
        font_size=13.2, bold=True, color=CRIMSON,
    )
    add_badge(
        slide, 5.75, 3.79, 3.77, 0.32, "O(N + B log B + R(T_r + B + S log B + R))",
        fill=NAVY, color=WHITE, font_size=9.8, font_name=FONT_MONO,
    )

    cb_steps = [
        ("T₁: Xác thực khách", "FindCustomer(N) trên SLL;\nkiểm tra ngày & số khách.", "O(N)", NAVY),
        ("T₂: Tìm & chọn phòng", "AvailableRooms + Display\n+ SelectAvailableRoom(R).", "O(R(T_r+B+S log B+R))", CRIMSON),
        ("T₃: Sinh mã & xem trước", "FindRoom O(log R), Price O(T_r),\nNewBookingID O(B log B),\nDisplayBooking O(N).", "O(N+T_r+log R+B log B)", AMBER_DARK),
        ("T₄: Tái kiểm & chèn", "Gọi lại AvailableRooms,\nContainsRoomKey O(R),\nbookings.insert O(log B).", "O(R(T_r+B+S log B+R))", TEAL),
    ]
    cx = 0.50
    cw = 2.13
    for idx, (st, sd, sc, clr) in enumerate(cb_steps):
        add_card(slide, cx, 4.20, cw, 1.76, fill=CARD_BG, border_color=clr, border_pt=0.9, rounded=True)
        tb = add_textbox(slide, cx + 0.08, 4.26, cw - 0.16, 1.32)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(st, {"size": 10.8, "bold": True, "color": clr})],
                [(sd, {"size": 9.8, "color": INK})],
            ],
            space_after=3, line_spacing=1.08,
        )
        add_badge(slide, cx + 0.08, 5.60, cw - 0.16, 0.28, sc, fill=clr, color=WHITE, font_size=8.6, font_name=FONT_MONO)
        if idx < 3:
            add_arrow_connector(slide, cx + cw + 0.02, 5.08, cx + cw + 0.14, 5.08, color=CRIMSON, width_pt=1.5)
        cx += cw + 0.16

    # Key insight strip at bottom of panel
    add_textbox(
        slide, 0.50, 6.08, 9.00, 0.56,
        "Nhận xét thuật toán: Thao tác chèn booking mới vào AvlTree<Booking> chỉ tốn O(log B), nhưng độ phức tạp tổng thể bị chi phối bởi "
        "AvailableRooms vì bookings được đánh chỉ mục theo Booking.ID thay vì theo phòng, cộng thêm pushBack O(R²) trên SingleLinkedList<RoomKey>.",
        font_size=10.6, italic=True, color=INK,
    )

    set_notes(
        slide,
        "Luận điểm chính: Hai chức năng CheckRoomAvailability và CreateBooking minh họa rất rõ cách tổng hợp T = T1 + T2 + T3 + T4.\n"
        "Chi tiết kỹ thuật: Chú ý số hạng R² trong AvailableRooms xuất phát trực tiếp từ mã nguồn thực tế — do kết quả phòng khả dụng lưu trong "
        "SingleLinkedList<RoomKey> không có tail nên k ≤ R lần pushBack tốn tổng Σi = O(R²), đồng thời hấp thụ số hạng O(R log R).",
    )


def build_slide_15_vip_analysis(prs: Presentation) -> None:
    """Slide 15: Deep-dive Analysis of ProcessHighestPriorityRequest() (VIP Queue)."""
    slide = new_wide_slide(
        prs,
        "Phân tích ProcessHighestPriorityRequest() — Vai trò của PriorityQueue AVL",
        page_num=15,
        section_tag="Phần 4 — Chương 3: Phân tích độ phức tạp thuật toán",
    )

    # 3-phase flow across top
    phases = [
        ("T₁: Xây dựng hàng đợi\nBuildQueue(data)",
         "• Duyệt toàn bộ V nút trong\n  data.vipBookingRequests.\n"
         "• Đẩy V_p ≤ V yêu cầu Pending\n  vào PriorityQueue<QueueEntry>.\n"
         "• Mỗi phép push() cân bằng AVL\n  tốn O(log V_p).",
         "O(V + V_p log V_p)", TEAL, TEAL_SOFT),
        ("T₂: Vòng lặp xử lý ưu tiên\n(chạy tối đa V_p vòng)",
         "Mỗi vòng lặp thực hiện:\n"
         "• queue.top(): O(1), pop(): O(log V_p)\n"
         "• FindRequest: O(V), FindCustomer: O(N)\n"
         "• Kiểm phòng: nếu phòng chỉ định -> O(log R + T_r + B + S log B); "
         "nếu phòng bất kỳ -> duyệt R phòng tốn O(R(T_r + B + S log B)).",
         "O(V_p(log V_p + V + N + R(T_r+B+S log B)))", CRIMSON, CRIMSON_SOFT),
        ("T₃: Duyệt & chèn Booking\n(chạy tối đa 1 lần rồi return)",
         "Khi tìm thấy yêu cầu hợp lệ đầu tiên có phòng khả dụng:\n"
         "• PriceForRoom: O(T_r)\n"
         "• NewBookingID: O(B log B)\n"
         "• bookings.contains/insert:\n  O(log B) trên AvlTree.",
         "O(T_r + B log B)", NAVY, NAVY_SOFT),
    ]
    px = 0.34
    pwidths = [2.62, 3.84, 2.58]
    for idx, (pt, pd, pc, clr, bg) in enumerate(phases):
        w = pwidths[idx]
        add_card(
            slide, px, 1.06, w, 3.22,
            fill=bg, border_color=clr, border_pt=1.1, rounded=True,
            accent_bar_color=clr, accent_side="top", accent_thickness=0.07,
        )
        tb = add_textbox(slide, px + 0.10, 1.18, w - 0.20, 2.58)
        add_rich_paragraphs(
            tb.text_frame,
            [
                [(pt, {"size": 11.8, "bold": True, "color": clr})],
                [(pd, {"size": 10.3, "color": INK})],
            ],
            space_after=5, line_spacing=1.12,
        )
        add_badge(slide, px + 0.10, 3.86, w - 0.20, 0.32, pc, fill=clr, color=WHITE, font_size=8.8 if idx == 1 else 9.6, font_name=FONT_MONO)
        if idx < 2:
            add_arrow_connector(slide, px + w + 0.02, 2.66, px + w + 0.14, 2.66, color=CRIMSON, width_pt=1.8)
        px += w + 0.16

    # Formula Synthesis Bar
    add_card(
        slide, 0.34, 4.46, 9.32, 0.72,
        fill=NAVY, border_color=NAVY, rounded=True,
    )
    add_textbox(
        slide, 0.50, 4.52, 9.00, 0.60,
        "Tổng hợp độ phức tạp:   T  =  O( V + B log B + V_p · (log V_p + V + N + R(T_r + B + S log B)) )",
        font_name=FONT_MONO, font_size=11.5, bold=True, color=WHITE, align=PP_ALIGN.CENTER, valign=MSO_ANCHOR.MIDDLE,
    )

    # Bottom Comparison Box: Impact of refactoring PriorityQueue to Direct AVL
    add_card(
        slide, 0.34, 5.34, 9.32, 1.42,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
        accent_bar_color=AMBER, accent_side="left", accent_thickness=0.08,
    )
    btb = add_textbox(slide, 0.52, 5.42, 9.00, 1.28)
    add_rich_paragraphs(
        btb.text_frame,
        [
            [("Ý nghĩa kỹ thuật của việc cài đặt PriorityQueue bằng cây AVL nội bộ:", {"size": 12.2, "bold": True, "color": AMBER_DARK})],
            [("• Trước khi tối ưu (danh sách có thứ tự): ", {"bold": True}), ("Mỗi phép ", {}), ("push()", {"font": FONT_MONO, "size": 10.5}), (" tốn O(V_p) -> ", {}), ("BuildQueue", {"font": FONT_MONO, "size": 10.5}), (" tốn ", {}), ("O(V_p²)", {"font": FONT_MONO, "size": 10.5, "bold": True, "color": CRIMSON}), (".", {})],
            [("• Sau khi cài đặt cây AVL trực tiếp + topNode: ", {"bold": True, "color": TEAL}), ("BuildQueue", {"font": FONT_MONO, "size": 10.5}), (" giảm xuống ", {}), ("O(V + V_p log V_p)", {"font": FONT_MONO, "size": 10.5, "bold": True, "color": TEAL}), (", ", {}), ("top()", {"font": FONT_MONO, "size": 10.5}), (" là ", {}), ("O(1)", {"font": FONT_MONO, "size": 10.5, "bold": True, "color": TEAL}), (" — bước dựng hàng đợi không còn là điểm nghẽn chi phối hàm.", {})],
        ],
        default_size=11.0,
        space_after=4,
        line_spacing=1.12,
    )

    set_notes(
        slide,
        "Luận điểm chính: ProcessHighestPriorityRequest là chức năng tiêu biểu nhất thể hiện sức mạnh kết hợp của cả 3 CTDL: "
        "SingleLinkedList (lưu VIP), PriorityQueue AVL (xếp hạng ưu tiên) và AvlTree (tra cứu phòng & chèn Booking xác nhận).\n"
        "Điểm nhấn: Quá trình tự động từ chối (Rejected) các yêu cầu quá hạn hoặc khách ngừng hoạt động giải thích vì sao vòng lặp T2 "
        "chạy tối đa V_p lần trong trường hợp xấu nhất.",
    )


def build_slide_16_stay_invoice_analysis(prs: Presentation) -> None:
    """Slide 16: Side-by-side Decomposition of CheckIn, CheckOut, RecordPayment."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 4. CHƯƠNG 3 — PHÂN TÍCH ĐỘ PHỨC TẠP THUẬT TOÁN",
        "CheckIn(), CheckOut() và RecordPayment(): Sinh mã trên SLL tạo cận trên bậc hai",
        page_num=16,
    )

    cards = [
        ("CheckIn()", "src/StayManagement.cpp",
         [
             ("T₁: Xác thực booking & phòng", "FindBooking O(log B), FindRoom O(log R), kiểm stay hoạt động O(S)."),
             ("T₂: Sinh mã & kiểm g ≤ G khách", "NewStayID tốn O(S²); mỗi khách gọi FindCustomer O(N), HasGuest & pushBack O(g)."),
             ("T₃: Ghi nhận lưu trú", "PrintStay O(log B + G·N), stays.pushBack O(S), Room -> Occupied O(1)."),
         ],
         "O(log B + log R + S² + G(N+G))",
         NAVY, NAVY_SOFT),
        ("CheckOut()", "src/StayManagement.cpp",
         [
             ("T₁: Tra cứu liên thực thể", "FindStay O(S), FindBooking O(log B), FindRoom O(log R), HasInvoiceForStay O(I)."),
             ("T₂: Tính tiền & sinh mã chứng từ", "Tính số đêm O(1); NewInvoiceID tốn O(I²); tối đa 2 lần NewPaymentID tốn O(P²)."),
             ("T₃: Lưu & giải phóng phòng", "invoices.pushBack O(I), ≤2 payments.pushBack O(P), HasActiveStayOnRoom O(S)."),
         ],
         "O(log B + log R + S + I² + P²)",
         CRIMSON, CRIMSON_SOFT),
        ("RecordPayment()", "src/InvoiceAndPayment.cpp",
         [
             ("T₁: Tra cứu hóa đơn & số dư", "FindInvoice O(I) trên data.invoices và InvoiceBalance O(P) trên data.payments."),
             ("T₂: Sinh mã & xác thực tiền", "NewPaymentID tốn O(P²) khi mọi giao dịch cùng ngày; kiểm 0 < amt ≤ bal O(1)."),
             ("T₃: Ghi nhận & cập nhật trạng thái", "payments.pushBack O(P), RefreshInvoiceStatus O(P), tính lại số dư in kết quả O(P)."),
         ],
         "O(I + P²)",
         TEAL, TEAL_SOFT),
    ]

    cx = 0.34
    cw = 2.98
    for title, src, steps, bigo, clr, bg in cards:
        add_card(
            slide, cx, 1.40, cw, 5.28,
            fill=WHITE, border_color=clr, border_pt=1.1, rounded=True,
            accent_bar_color=clr, accent_side="top", accent_thickness=0.07,
        )
        add_textbox(slide, cx + 0.12, 1.52, cw - 0.24, 0.32, title, font_name=FONT_MONO, font_size=14, bold=True, color=clr)
        add_textbox(slide, cx + 0.12, 1.82, cw - 0.24, 0.24, src, font_name=FONT_MONO, font_size=9.2, italic=True, color=MUTED)

        sy = 2.14
        for st, sd in steps:
            add_card(slide, cx + 0.12, sy, cw - 0.24, 1.18, fill=bg, border_color=BORDER, border_pt=0.7, rounded=True)
            tb = add_textbox(slide, cx + 0.18, sy + 0.05, cw - 0.36, 1.08)
            add_rich_paragraphs(
                tb.text_frame,
                [
                    [(st, {"size": 10.6, "bold": True, "color": clr})],
                    [(sd, {"size": 10.0, "color": INK})],
                ],
                space_after=2, line_spacing=1.08,
            )
            sy += 1.28

        # Final Big-O badge at bottom of card
        add_badge(
            slide, cx + 0.12, 6.08, cw - 0.24, 0.46, bigo,
            fill=clr, color=WHITE, font_size=9.5 if len(bigo) > 20 else 11.0, font_name=FONT_MONO,
        )
        cx += cw + 0.21

    set_notes(
        slide,
        "Luận điểm chính: Ở 3 nghiệp vụ lưu trú và tài chính này, các thao tác tra cứu phòng và booking đều chỉ mất O(log R) và O(log B), "
        "nhưng cận trên trường hợp xấu nhất lại là bậc hai S², I², P².\n"
        "Nguyên nhân chính xác từ mã nguồn: Các hàm NewStayID, NewInvoiceID, NewPaymentID dò số thứ tự từ 1 và mỗi ứng viên lại duyệt tuyến tính "
        "toàn bộ SingleLinkedList. Nếu mọi bản ghi sinh cùng một ngày, tổng phép so sánh là 1 + 2 + ... + X = O(X²).",
    )


def build_slide_17_menu_complexity_summary(prs: Presentation) -> None:
    """Slide 17: Complete 8-Function Complexity Summary Table + 2 Bottlenecks."""
    slide = new_wide_slide(
        prs,
        "Tổng hợp độ phức tạp 8 chức năng chính và 2 điểm nghẽn hệ thống",
        page_num=17,
        section_tag="Phần 4 — Chương 3: Tổng hợp kết quả phân tích",
    )

    add_styled_table(
        slide, 0.34, 1.02, 9.32, 4.18,
        headers=["Chức năng nghiệp vụ (Hàm)", "Độ phức tạp xấu nhất (Big-O)", "Thành phần chi phối chính"],
        rows=[
            ["1. Tìm kiếm khách (SearchCustomer)", "O(N · L_c · L_q)", "Duyệt N khách × so khớp chuỗi con (O(N) khi L=O(1))"],
            ["2. Kiểm phòng trống (CheckRoomAvailability)", "O(R(T_r + B + S log B + R))", "Quét B booking & S stay cho mỗi phòng + pushBack SLL"],
            ["3. Tạo đặt phòng (CreateBooking)", "O(N + B log B + R(T_r+B+S log B+R))", "AvailableRooms (2 lần) + NewBookingID O(B log B)"],
            ["4. Xử lý VIP (ProcessHighestPriorityRequest)", "O(V+B log B+V_p(log V_p+V+N+R(...)))", "BuildQueue O(V+V_p log V_p); kiểm phòng theo V_p"],
            ["5. Nhận phòng (CheckIn)", "O(log B + log R + S² + G(N + G))", "NewStayID O(S²) + tra cứu g ≤ G khách đi cùng"],
            ["6. Trả phòng (CheckOut)", "O(log B + log R + S + I² + P²)", "NewInvoiceID O(I²) + tối đa 2 lần NewPaymentID O(P²)"],
            ["7. Tạo hóa đơn (CreateInvoice)", "O(log B + S + I² + P)", "NewInvoiceID O(I²) + tính số dư PrintInvoice O(P)"],
            ["8. Ghi thanh toán (RecordPayment)", "O(I + P²)", "FindInvoice O(I) + NewPaymentID O(P²) + cập nhật O(P)"],
        ],
        col_widths=[3.02, 2.86, 3.44],
        header_fill=CRIMSON,
        font_size=9.7,
        header_size=10.3,
        mono_cols=(1,),
        row_heights=[0.38, 0.47, 0.48, 0.48, 0.48, 0.47, 0.47, 0.47, 0.48],
    )

    # Bottom two-column insight strip
    add_card(
        slide, 0.34, 5.34, 4.54, 1.44,
        fill=TEAL_SOFT, border_color=TEAL, border_pt=1.0, rounded=True,
        accent_bar_color=TEAL, accent_side="left", accent_thickness=0.07,
    )
    b1 = add_textbox(slide, 0.50, 5.42, 4.28, 1.30)
    add_rich_paragraphs(
        b1.text_frame,
        [
            [("Điểm mạnh đã đạt được nhờ 2 cây AVL", {"size": 12.0, "bold": True, "color": TEAL})],
            [("Tra cứu Room, Booking, xác thực ngày giữ phòng StayReservedUntil và vận hành hàng đợi ưu tiên VIP đều đạt O(log n) / O(1).", {"size": 10.8, "color": INK})],
        ],
        space_after=3,
    )

    add_card(
        slide, 5.12, 5.34, 4.54, 1.44,
        fill=CRIMSON_SOFT, border_color=CRIMSON, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.07,
    )
    b2 = add_textbox(slide, 5.28, 5.42, 4.28, 1.30)
    add_rich_paragraphs(
        b2.text_frame,
        [
            [("2 điểm nghẽn hệ thống nhận diện từ mã nguồn", {"size": 12.0, "bold": True, "color": CRIMSON})],
            [("(i) Kiểm trùng lịch phải quét toàn bộ bookings/stays vì chỉ mục lập theo Booking.ID;  "
              "(ii) Sinh mã New*ID trên SLL có cận trên bậc hai O(X²) khi phát sinh nhiều bản ghi cùng ngày.", {"size": 10.6, "color": INK})],
        ],
        space_after=3,
    )

    set_notes(
        slide,
        "Luận điểm chính: Bảng tổng hợp 8 chức năng chính trên menu cho bức tranh toàn cảnh về hiệu năng hệ thống.\n"
        "Gợi ý nhấn mạnh với giảng viên: Việc chỉ ra trung thực 2 điểm nghẽn từ mã nguồn (quét lịch đặt phòng toàn cục và vòng lặp "
        "New*ID trên SLL) là cơ sở trực tiếp cho phần thực nghiệm ở Chương 4 và hướng phát triển ở phần Kết luận.",
    )


def build_slide_18_testing(prs: Presentation) -> None:
    """Slide 18: Test Environment & 9/9 Real Integration Test Cases (PASS)."""
    slide = new_twobar_slide(
        prs,
        "PHẦN 5. CHƯƠNG 4 — KIỂM THỬ VÀ ĐÁNH GIÁ KẾT QUẢ",
        "Môi trường thực nghiệm và kết quả 9/9 ca kiểm thử đúng đắn, nghiệp vụ & toàn vẹn",
        page_num=18,
    )

    # Top hardware/compiler environment strip (real measured specs!)
    add_card(
        slide, 0.34, 1.35, 9.32, 0.80,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=0.9, rounded=True,
    )
    etb = add_textbox(slide, 0.48, 1.40, 9.04, 0.70)
    add_rich_paragraphs(
        etb.text_frame,
        [
            [("Môi trường kiểm thử thực tế: ", {"size": 11.0, "bold": True, "color": NAVY}),
             ("Windows 10 Pro 64-bit  •  Intel Core i7-1185G7 @ 3.00 GHz (4C/8T)  •  RAM 15.73 GB", {"size": 10.8, "color": INK})],
            [("Biên dịch & test độc lập: ", {"size": 10.8, "bold": True, "color": CRIMSON}),
             ("GCC g++ 16.2.0 (MSYS2 UCRT64), -std=c++17 -O2 -Wall -Wextra -Wpedantic  •  report/tests/test_suite.cpp", {"font": FONT_MONO, "size": 9.3, "color": NAVY})],
        ],
        space_after=3,
        line_spacing=1.10,
    )

    # 9 Real Test Cases Table
    add_styled_table(
        slide, 0.34, 2.26, 9.32, 3.80,
        headers=["Mã ca", "Nhóm", "Nội dung kiểm chứng thực tế (test_suite.cpp)", "Kết quả"],
        rows=[
            ["TC-DSA-01", "CTDL", "SingleLinkedList<int>: biên rỗng (out_of_range), 1 phần tử, CRUD, sao chép sâu", "PASS"],
            ["TC-DSA-02", "CTDL", "AvlTree: 4 phép quay LL/RR/LR/RL + 5.000 bước ngẫu nhiên vs std::set (n=660, h≤11≤13)", "PASS"],
            ["TC-DSA-03", "CTDL", "PriorityQueue (AVL trực tiếp): rỗng, VIP 3 khóa, min-PQ 5.000 phần tử giảm dần", "PASS"],
            ["TC-BIZ-01", "Nghiệp vụ", "Chặn trùng phòng (1, 101) trong AvlTree<Room> và chặn trùng CCCD khách", "PASS"],
            ["TC-BIZ-02", "Nghiệp vụ", "Chặn booking chồng lấn [d, d+3) vs [d+1, d+5); chấp nhận nối tiếp [d+3, d+5)", "PASS"],
            ["TC-BIZ-03", "Nghiệp vụ", "Chuỗi Confirm → Deposit → CheckIn → TransferRoom → CheckOut → Payment → Refund", "PASS"],
            ["TC-BIZ-04", "Nghiệp vụ", "Hàng đợi VIP: tự từ chối quá hạn (Rejected), duyệt mức 1 trước mức 3", "PASS"],
            ["TC-INT-01", "Toàn vẹn", "Chu trình 7 bước Load → Save → Reload đối chiếu nguyên vẹn 8 tệp mẫu data/", "PASS"],
            ["TC-INT-02", "Toàn vẹn", "Khôi phục sau biến đổi dữ liệu & từ chối tệp lỗi khóa ngoại (ST-NOEXIST)", "PASS"],
        ],
        col_widths=[1.22, 1.10, 6.08, 0.92],
        header_fill=NAVY,
        font_size=9.7,
        header_size=10.3,
        mono_cols=(0,),
        center_cols=(1, 3),
        pass_col=3,
        row_heights=[0.35, 0.38, 0.39, 0.38, 0.38, 0.39, 0.39, 0.38, 0.38, 0.38],
    )

    # Bottom summary badge strip
    add_card(
        slide, 0.34, 6.20, 9.32, 0.50,
        fill=TEAL_SOFT, border_color=TEAL, border_pt=1.0, rounded=True,
    )
    add_textbox(
        slide, 0.48, 6.24, 9.04, 0.42,
        "Kết quả tổng thể: 9/9 ca kiểm thử PASS (mã thoát 0, 0 cảnh báo)  •  Chương trình chính CMake/Ninja biên dịch sạch 0 warning.",
        font_size=11.0, bold=True, color=TEAL, valign=MSO_ANCHOR.MIDDLE,
    )

    set_notes(
        slide,
        "Luận điểm chính: Hệ thống không chỉ phân tích lý thuyết mà được xác minh bằng bộ kiểm thử tự động 9 ca độc lập "
        "trên cả 3 tầng: cấu trúc dữ liệu, ràng buộc nghiệp vụ và toàn vẹn dữ liệu file.\n"
        "Chi tiết đáng chú ý: Trong TC-DSA-02, sau 5.000 thao tác ngẫu nhiên còn 660 nút, chiều sâu tối đa đo được là 11, "
        "thỏa mãn chặt cận lý thuyết AVL ⌊1.4404 log₂(662)⌋ = 13.",
    )


def build_slide_19_benchmark_trees(prs: Presentation) -> None:
    """Slide 19: Native Editable PowerPoint Benchmark Charts for AvlTree & PriorityQueue."""
    slide = new_wide_slide(
        prs,
        "Hiệu năng thực nghiệm AvlTree & PriorityQueue (n = 1.000 → 100.000)",
        page_num=19,
        section_tag="Phần 5 — Chương 4: Kiểm thử hiệu năng (trung vị 5 lượt, -O2)",
    )

    avl_rows = load_csv_dicts(TESTS_DIR / "bench_avl.csv")
    pq_rows = load_csv_dicts(TESTS_DIR / "bench_pq.csv")

    # Left Chart: AvlTree vs std::set (Insert & 10k Find) — Native Editable XY Chart
    avl_data = XyChartData()
    s1 = avl_data.add_series("AvlTree Insert (n)")
    s2 = avl_data.add_series("std::set Insert (n) [baseline]")
    s3 = avl_data.add_series("AvlTree Find (10k)")
    s4 = avl_data.add_series("std::set Find (10k) [baseline]")
    for r in avl_rows:
        n_k = float(r["n"]) / 1000.0
        s1.add_data_point(n_k, float(r["avl_insert_ms"]))
        s2.add_data_point(n_k, float(r["set_insert_ms"]))
        s3.add_data_point(n_k, float(r["avl_search_ms"]))
        s4.add_data_point(n_k, float(r["set_search_ms"]))

    add_card(slide, 0.34, 1.02, 4.56, 3.86, fill=WHITE, border_color=BORDER, border_pt=0.9, rounded=True)
    ch1 = slide.shapes.add_chart(
        XL_CHART_TYPE.XY_SCATTER_LINES, Inches(0.42), Inches(1.10), Inches(4.40), Inches(3.70), avl_data
    ).chart
    style_xy_chart(
        ch1,
        "AvlTree<int> vs std::set<int> (ms)",
        "Quy mô n (×1.000 phần tử)",
        "Thời gian trung vị (ms)",
        [CRIMSON, NAVY, TEAL, AMBER],
        dashed_indices=(1, 3),
        x_max=105.0,
    )

    # Right Chart: PriorityQueue (Direct AVL) vs std::priority_queue — Native Editable XY Chart
    pq_data = XyChartData()
    p1 = pq_data.add_series("Custom PQ Push (n)")
    p2 = pq_data.add_series("Custom PQ Pop (n)")
    p3 = pq_data.add_series("std::pq Push (n) [baseline]")
    p4 = pq_data.add_series("std::pq Pop (n) [baseline]")
    for r in pq_rows:
        n_k = float(r["n"]) / 1000.0
        p1.add_data_point(n_k, float(r["custom_push_ms"]))
        p2.add_data_point(n_k, float(r["custom_pop_ms"]))
        p3.add_data_point(n_k, float(r["std_push_ms"]))
        p4.add_data_point(n_k, float(r["std_pop_ms"]))

    add_card(slide, 5.10, 1.02, 4.56, 3.86, fill=WHITE, border_color=BORDER, border_pt=0.9, rounded=True)
    ch2 = slide.shapes.add_chart(
        XL_CHART_TYPE.XY_SCATTER_LINES, Inches(5.18), Inches(1.10), Inches(4.40), Inches(3.70), pq_data
    ).chart
    style_xy_chart(
        ch2,
        "PriorityQueue (AVL) vs std::priority_queue (ms)",
        "Quy mô n (×1.000 phần tử)",
        "Thời gian trung vị (ms)",
        [CRIMSON, TEAL, NAVY, AMBER],
        dashed_indices=(2, 3),
        x_max=105.0,
    )

    # Bottom 2 Key Quantitative Insights
    add_card(
        slide, 0.34, 5.04, 4.56, 1.74,
        fill=TEAL_SOFT, border_color=TEAL, border_pt=1.0, rounded=True,
        accent_bar_color=TEAL, accent_side="left", accent_thickness=0.07,
    )
    i1 = add_textbox(slide, 0.50, 5.12, 4.30, 1.60)
    add_rich_paragraphs(
        i1.text_frame,
        [
            [("AvlTree đạt chuẩn O(log n) & tìm nhanh hơn std::set", {"size": 11.8, "bold": True, "color": TEAL})],
            [("• 10.000 truy vấn Find: ", {"bold": True}), ("0,20 ms (n=1k) -> 0,53 ms (n=100k), chỉ tăng 2,7× khi n tăng 100×.", {})],
            [("• Ở n = 100.000: ", {"bold": True}), ("AvlTree Find (0,53 ms) nhanh hơn std::set (0,69 ms) nhờ chiều cao AVL chặt hơn Red-Black Tree.", {})],
        ],
        default_size=10.5, space_after=4, line_spacing=1.10,
    )

    add_card(
        slide, 5.10, 5.04, 4.56, 1.74,
        fill=NAVY_SOFT, border_color=NAVY, border_pt=1.0, rounded=True,
        accent_bar_color=NAVY, accent_side="left", accent_thickness=0.07,
    )
    i2 = add_textbox(slide, 5.26, 5.12, 4.30, 1.60)
    add_rich_paragraphs(
        i2.text_frame,
        [
            [("PriorityQueue AVL mở rộng trơn tru theo O(n log n)", {"size": 11.8, "bold": True, "color": NAVY})],
            [("• Ở n = 100.000: ", {"bold": True}), ("Push 22,93 ms, Pop 7,48 ms (nhanh gấp 3× nhờ removeMin đi biên trái với 0 phép so sánh).", {})],
            [("• Lưu ý đối chứng: ", {"bold": True, "color": CRIMSON}), ("std::set / std::pq chỉ làm mốc so sánh; đống nhị phân trên mảng lợi thế cache CPU hơn nút heap.", {})],
        ],
        default_size=10.5, space_after=4, line_spacing=1.10,
    )

    set_notes(
        slide,
        "Luận điểm chính: Hai biểu đồ dữ liệu thực nghiệm (trích nguyên bản từ report/tests/bench_avl.csv và bench_pq.csv) "
        "khẳng định cả AvlTree và PriorityQueue đều mở rộng đúng theo cận lý thuyết O(log n) / O(n log n) đến 100.000 phần tử.\n"
        "Điểm nhấn: std::set và std::priority_queue chỉ đóng vai trò baseline đối chứng hiệu năng, tuyệt đối không dùng thay thế "
        "cài đặt của nhóm. Nhấn mạnh ở n=100.000, AvlTree::contains nhanh hơn std::set (0,534 ms vs 0,687 ms).",
    )


def build_slide_20_benchmark_sll_theory(prs: Presentation) -> None:
    """Slide 20: Native Editable SLL Benchmark Chart + Theory vs Empirical Matrix."""
    slide = new_wide_slide(
        prs,
        "Thực nghiệm SingleLinkedList và đối chiếu lý thuyết Big-O",
        page_num=20,
        section_tag="Phần 5 — Chương 4: Đối chiếu lý thuyết và thực nghiệm",
    )

    sll_rows = load_csv_dicts(TESTS_DIR / "bench_lists.csv")

    # Left: Native Editable XY Chart showing O(n^2) parabola of pushBack vs O(n) pushFront/search
    sll_data = XyChartData()
    l1 = sll_data.add_series("pushBack (n lần) — O(n²)")
    l2 = sll_data.add_series("search (1k truy vấn) — O(n)")
    l3 = sll_data.add_series("pushFront (n lần) — O(n)")
    for r in sll_rows:
        n_k = float(r["n"]) / 1000.0
        l1.add_data_point(n_k, float(r["sll_push_back_ms"]))
        l2.add_data_point(n_k, float(r["sll_search_1k_ms"]))
        l3.add_data_point(n_k, float(r["sll_push_front_ms"]))

    add_card(slide, 0.34, 1.02, 4.76, 4.10, fill=WHITE, border_color=BORDER, border_pt=0.9, rounded=True)
    ch3 = slide.shapes.add_chart(
        XL_CHART_TYPE.XY_SCATTER_LINES, Inches(0.42), Inches(1.10), Inches(4.60), Inches(3.94), sll_data
    ).chart
    style_xy_chart(
        ch3,
        "SingleLinkedList<int>: pushBack O(n²) vs pushFront & search (ms)",
        "Quy mô n (×1.000 phần tử)",
        "Thời gian trung vị (ms)",
        [CRIMSON, AMBER, TEAL],
        x_max=21.0,
    )

    # Bottom-left numeric callout
    add_card(
        slide, 0.34, 5.26, 4.76, 1.52,
        fill=CRIMSON_SOFT, border_color=CRIMSON, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.07,
    )
    bl = add_textbox(slide, 0.50, 5.34, 4.48, 1.38)
    add_rich_paragraphs(
        bl.text_frame,
        [
            [("Bằng chứng thực nghiệm cho việc thiếu con trỏ tail:", {"size": 11.5, "bold": True, "color": CRIMSON})],
            [("• pushBack (10k -> 20k): ", {"bold": True}), ("108,09 ms -> 439,64 ms (tăng đúng ", {}), ("4,07× ≈ 2²", {"bold": True, "color": CRIMSON}), (").", {})],
            [("• Ở n = 20.000: ", {"bold": True}), ("pushFront chỉ tốn ", {}), ("1,38 ms", {"bold": True, "color": TEAL}), (" — nhanh hơn pushBack tới ", {}), ("319×", {"bold": True, "color": TEAL}), ("!", {})],
        ],
        default_size=10.6, space_after=4, line_spacing=1.10,
    )

    # Right: Theory vs Empirical Alignment Table
    add_textbox(
        slide, 5.30, 1.04, 4.36, 0.30, "Đối chiếu độ phức tạp lý thuyết và đo đạc thực tế",
        font_size=12.8, bold=True, color=NAVY,
    )
    add_styled_table(
        slide, 5.30, 1.38, 4.36, 3.74,
        headers=["Thao tác", "Lý thuyết", "Xu hướng đo thực tế"],
        rows=[
            ["AvlTree::contains\n(10k truy vấn)", "O(log n)", "0,20 → 0,53 ms khi n tăng 100× (1k→100k); nhanh hơn SLL ~780× mỗi truy vấn"],
            ["PriorityQueue\npush / pop (n lần)", "O(n log n)", "Push 22,93 ms & Pop 7,48 ms tại n=100k; tăng đúng xu hướng n·log n"],
            ["SingleLinkedList\npushFront (n lần)", "O(n)\n(O(1)/lần)", "0,16 → 1,38 ms (1k→20k); giữ chi phí hằng số cho mỗi phép chèn đầu"],
            ["SingleLinkedList\nsearch (1k lần)", "O(n)", "20,14 → 41,40 ms khi n gấp đôi (10k→20k) — tăng đúng 2,06× (tuyến tính)"],
            ["SingleLinkedList\npushBack (n lần)", "O(n²)\n(O(n)/lần)", "108,09 → 439,64 ms khi n gấp đôi (10k→20k) — tăng đúng 4,07× (parabol)"],
        ],
        col_widths=[1.34, 0.88, 2.14],
        header_fill=NAVY,
        font_size=9.5,
        header_size=10.2,
        mono_cols=(1,),
        center_cols=(1,),
        row_heights=[0.36, 0.70, 0.68, 0.66, 0.66, 0.68],
    )

    # Bottom-right takeaway card
    add_card(
        slide, 5.30, 5.26, 4.36, 1.52,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
    )
    br = add_textbox(slide, 5.44, 5.34, 4.10, 1.38)
    add_rich_paragraphs(
        br.text_frame,
        [
            [("Chênh lệch tra cứu cân bằng vs tuyến tính", {"size": 11.5, "bold": True, "color": AMBER_DARK})],
            [("1.000 truy vấn SLL::search trên 20.000 phần tử mất ", {"size": 10.6}),
             ("41,40 ms", {"size": 10.6, "bold": True, "color": CRIMSON}),
             (", trong khi ", {"size": 10.6}),
             ("10.000 truy vấn AvlTree::contains", {"size": 10.6, "bold": True, "color": TEAL}),
             (" trên ", {"size": 10.6}),
             ("100.000 phần tử", {"size": 10.6, "bold": True, "color": TEAL}),
             (" chỉ mất ", {"size": 10.6}),
             ("0,53 ms", {"size": 10.6, "bold": True, "color": TEAL}),
             (" — khẳng định giá trị của AvlTree cho Room & Booking.", {"size": 10.6})],
        ],
        space_after=3, line_spacing=1.10,
    )

    set_notes(
        slide,
        "Luận điểm chính: Đường cong parabol rõ nét của SingleLinkedList::pushBack (tăng 4,07× khi nhân đôi dữ liệu) "
        "là minh họa trực quan nhất cho sự khớp tuyệt đối giữa phân tích Big-O lý thuyết và thực nghiệm thực tế.\n"
        "Nhấn mạnh: Con số so sánh 41,40 ms (1k truy vấn SLL trên 20k nút) so với 0,53 ms (10k truy vấn AvlTree trên 100k nút) "
        "chứng minh quyết định chọn AvlTree cho Room và Booking là hoàn toàn xác đáng.",
    )


def build_slide_21_conclusion(prs: Presentation) -> None:
    """Slide 21: Conclusion — Achievements, Identified Limitations & Future Work (Layout 4)."""
    slide = new_sidebar_slide(prs, "Kết luận & Hướng phát triển", page_num=21)

    # Top Block: Key Achievements
    add_card(
        slide, 3.90, 1.16, 5.76, 2.74,
        fill=TEAL_SOFT, border_color=TEAL, border_pt=1.0, rounded=True,
        accent_bar_color=TEAL, accent_side="top", accent_thickness=0.07,
    )
    t1 = add_textbox(slide, 4.06, 1.30, 5.46, 2.52)
    add_rich_paragraphs(
        t1.text_frame,
        [
            [("Kết quả đạt được", {"size": 14.0, "bold": True, "color": TEAL})],
            [("Hoàn thiện hệ thống C++17 (6 nhóm nghiệp vụ): ", {"bold": True}),
             ("Vận hành đầy đủ từ hồ sơ khách, loại phòng, phòng, đặt phòng + hàng đợi VIP, lưu trú tới hóa đơn & thanh toán với 8 tệp lưu trữ bền vững.", {})],
            [("Tự cài đặt 3 CTDL lõi bằng Template & OOP: ", {"bold": True}),
             ("SingleLinkedList<T>, AvlTree<T> và PriorityQueue<T, Compare> (AVL nội bộ kèm topNode O(1)), tuân thủ Rule of Five.", {})],
            [("Phân tích & kiểm chứng nhất quán: ", {"bold": True}),
             ("Big-O suy trực tiếp từ mã nguồn; 9/9 ca kiểm thử PASS; benchmark đến 100.000 phần tử khớp chặt lý thuyết.", {})],
        ],
        default_size=11.4,
        space_after=5,
        line_spacing=1.12,
        bullet="✓",
        bullet_color=TEAL,
        skip_first_bullet=True,
    )

    # Bottom Block: Limitations & Concrete Improvements
    add_card(
        slide, 3.90, 4.10, 5.76, 2.74,
        fill=AMBER_SOFT, border_color=AMBER, border_pt=1.0, rounded=True,
        accent_bar_color=CRIMSON, accent_side="top", accent_thickness=0.07,
    )
    t2 = add_textbox(slide, 4.06, 4.24, 5.46, 2.52)
    add_rich_paragraphs(
        t2.text_frame,
        [
            [("Hạn chế hiện tại & hướng cải tiến có căn cứ", {"size": 14.0, "bold": True, "color": CRIMSON})],
            [("1. Bổ sung con trỏ tail cho SingleLinkedList<T>: ", {"bold": True, "color": NAVY}),
             ("Giảm ngay chi phí pushBack() từ O(n) xuống O(1) và loại bỏ hạng tử R² trong AvailableRooms.", {})],
            [("2. Tối ưu sinh mã & chỉ mục phụ cho Booking: ", {"bold": True, "color": NAVY}),
             ("Thay vòng lặp New*ID trên SLL bằng bộ đếm tăng dần theo ngày (O(1)); thêm chỉ mục Booking theo phòng để tăng tốc kiểm tra trùng lịch.", {})],
            [("3. Hoàn thiện tệp test/test_dsa.cpp gốc: ", {"bold": True, "color": NAVY}),
             ("Sửa lệnh #include \"DSA/Structure/DynamicArray.hpp\" chưa tồn tại trong repo gốc và tích hợp bộ test_suite.cpp vào CTest.", {})],
        ],
        default_size=11.2,
        space_after=5,
        line_spacing=1.12,
    )

    set_notes(
        slide,
        "Luận điểm chính: Tóm gọn 3 thành tựu đã hoàn thiện và 3 hướng cải tiến cụ thể đều bắt nguồn trực tiếp từ các bằng chứng "
        "trong mã nguồn và số liệu đo đạc.\n"
        "Chuẩn bị cho phần hỏi đáp: Ba cải tiến này (thêm tail cho SLL, bộ đếm sinh mã theo ngày + chỉ mục phụ theo phòng, "
        "và sửa include test_dsa.cpp) là những câu trả lời rất thuyết phục nếu giảng viên hỏi về cách nâng cấp hiệu năng hệ thống.",
    )


def build_slide_22_thankyou(prs: Presentation) -> None:
    """Slide 22: Thank You / Q&A (Layout 9, official HUST crimson sidebar)."""
    slide = new_sidebar_slide(prs, "", page_num=22, is_thankyou=True)

    add_textbox(
        slide, 4.10, 2.05, 5.40, 0.90, "CẢM ƠN ĐÃ LẮNG NGHE!",
        font_size=31, bold=True, color=CRIMSON, align=PP_ALIGN.CENTER, valign=MSO_ANCHOR.MIDDLE,
    )

    bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(5.80), Inches(3.02), Inches(2.00), Inches(0.06))
    bar.fill.solid()
    bar.fill.fore_color.rgb = AMBER
    bar.line.fill.background()
    bar.shadow.inherit = False

    add_textbox(
        slide, 4.10, 3.24, 5.40, 0.56, "Q & A  —  TRẢ LỜI CÂU HỎI HỘI ĐỒNG",
        font_size=16, bold=True, color=NAVY, align=PP_ALIGN.CENTER, valign=MSO_ANCHOR.MIDDLE,
    )

    # Compact team recap card
    add_card(
        slide, 4.25, 4.18, 5.10, 2.04,
        fill=CARD_BG, border_color=BORDER, border_pt=0.9, rounded=True,
        accent_bar_color=CRIMSON, accent_side="left", accent_thickness=0.07,
    )
    rtb = add_textbox(slide, 4.46, 4.28, 4.78, 1.88)
    add_rich_paragraphs(
        rtb.text_frame,
        [
            [("Đề tài: ", {"bold": True, "color": NAVY}), ("Hệ thống Quản lý Khách sạn một cơ sở bằng C++", {"bold": True, "color": INK})],
            [("GVHD: ", {"bold": True, "color": NAVY}), ("Đặng Hữu Tú   |   ", {"color": INK}), ("Nhóm 3 — Khoa Toán - Tin (HUST)", {"bold": True, "color": CRIMSON})],
            [("Thành viên nhóm:", {"size": 10.8, "bold": True, "color": NAVY})],
            [("Nguyễn Bá Việt Dũng (202518596)   •   Nguyễn Nhật Nguyên (202518680)\n"
              "Ngô Thắng Nhật Minh (202518664)   •   Đàm Đức Hải (202518608)", {"size": 10.2, "color": MUTED})],
        ],
        default_size=11.2,
        space_after=4,
        line_spacing=1.14,
    )

    set_notes(
        slide,
        "Kết thúc phần trình bày: Em xin cảm ơn thầy Đặng Hữu Tú và các bạn đã lắng nghe. "
        "Nhóm 3 rất mong nhận được các câu hỏi và góp ý của thầy và hội đồng để hoàn thiện hệ thống hơn nữa.",
    )


# =============================================================================
# UNUSED MEDIA PRUNING (Removes orphaned example photos safely)
# =============================================================================

def prune_unreferenced_media(pptx_path: Path) -> Tuple[int, int]:
    """Safely remove ppt/media/* files not referenced by any .rels file in the package."""
    tmp_path = pptx_path.with_suffix(".tmp.pptx")
    referenced = set()
    with zipfile.ZipFile(pptx_path, "r") as zin:
        for name in zin.namelist():
            if name.endswith(".rels"):
                data = zin.read(name).decode("utf-8", errors="ignore")
                for m in re.findall(r'Target="([^"]*media/[^"]+)"', data):
                    media_base = m.split("media/")[-1]
                    referenced.add(f"ppt/media/{media_base}")
        removed = 0
        kept = 0
        with zipfile.ZipFile(tmp_path, "w", compression=zipfile.ZIP_DEFLATED) as zout:
            for item in zin.infolist():
                if item.filename.startswith("ppt/media/") and item.filename not in referenced:
                    removed += 1
                    continue
                if item.filename.startswith("ppt/media/"):
                    kept += 1
                zout.writestr(item, zin.read(item.filename))
    os.replace(tmp_path, pptx_path)
    return kept, removed


# =============================================================================
# MAIN ENTRYPOINT
# =============================================================================

def build_presentation(template_path: Path, output_path: Path) -> None:
    prs = Presentation(str(template_path))
    clear_existing_slides(prs)

    builders = [
        build_slide_01_cover,
        build_slide_02_agenda,
        build_slide_03_problem_goals,
        build_slide_04_scope,
        build_slide_05_architecture,
        build_slide_06_lifecycle_persistence,
        build_slide_07_storage_vs_processing,
        build_slide_08_dsa_overview,
        build_slide_09_sll,
        build_slide_10_avl,
        build_slide_11_priority_queue,
        build_slide_12_dsa_summary,
        build_slide_13_analysis_helpers,
        build_slide_14_booking_analysis,
        build_slide_15_vip_analysis,
        build_slide_16_stay_invoice_analysis,
        build_slide_17_menu_complexity_summary,
        build_slide_18_testing,
        build_slide_19_benchmark_trees,
        build_slide_20_benchmark_sll_theory,
        build_slide_21_conclusion,
        build_slide_22_thankyou,
    ]
    for fn in builders:
        fn(prs)

    output_path.parent.mkdir(parents=True, exist_ok=True)
    prs.save(str(output_path))
    kept, removed = prune_unreferenced_media(output_path)
    print(f"Built {output_path} successfully: {len(prs.slides)} slides | media kept={kept}, pruned={removed}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Build HUST DSA Hotel Management presentation.")
    parser.add_argument("--template", type=Path, default=Path(DEFAULT_TEMPLATE))
    parser.add_argument("--output", type=Path, default=OUTPUT_PPTX)
    args = parser.parse_args()
    build_presentation(args.template, args.output)


if __name__ == "__main__":
    main()
