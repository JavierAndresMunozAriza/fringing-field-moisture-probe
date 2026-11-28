"""Build hardware/Guia_montaje.pdf from hardware/guia_montaje.md and hardware/figuras/*.svg.

Host tool, not part of the firmware. Requires: pip install markdown weasyprint
Usage (from the repository root):
    python3 hardware/build_guia_pdf.py

Text pages are A4 portrait; every figure goes on its own A4 landscape page so the
text inside the diagrams stays readable when printed.
"""

import logging
import re
import sys
from pathlib import Path

import markdown
from weasyprint import HTML

LOGGER = logging.getLogger(__name__)

HARDWARE_DIR = Path(__file__).resolve().parent
SOURCE_MD = HARDWARE_DIR / "guia_montaje.md"
OUTPUT_PDF = HARDWARE_DIR / "Guia_montaje.pdf"

TITLE = "Guía de montaje del prototipo"
SUBTITLE = "Sonda capacitiva de campo marginal para estimar la humedad en café y madera"
COURSE = "Universidad Nacional de Colombia · Ingeniería Electrónica · Campos Electromagnéticos"
AUTHORS = ("Mateo Alexander Cárdenas Cuesta", "Javier Andrés Muñoz Ariza", "Juan Esteban García Reza")
TOC_MARKER = "[TOC]"
TOC_DEPTH = "2-2"
EXIT_OK = 0
EXIT_ERROR = 1

# The PDF has no color-emoji font: use plain marks (the Markdown keeps the emoji).
SYMBOL_REPLACEMENTS = (
    ("✅", '<span class="mark-ok">✔</span>'),
    ("💡", '<span class="mark-tip">Consejo:</span>'),
)

# Links to other repository files cannot work inside a PDF: keep only their text.
LOCAL_LINK_PATTERN = re.compile(r'<a href="(?!#|https?:)[^"]*">(.*?)</a>', re.S)
FIGURE_PATTERN = re.compile(r'<p><img alt="(Figura[^"]*)" src="([^"]+)" ?/?></p>\s*(<p>.*?</p>)?', re.S)

CSS = """
@page { size: A4; margin: 20mm 18mm 20mm 18mm;
  @bottom-center { content: counter(page); font: 9pt 'DejaVu Sans'; color: #666; }
  @bottom-left { content: 'Guía de montaje · sonda capacitiva'; font: 8pt 'DejaVu Sans'; color: #999; } }
@page fig { size: A4 landscape; margin: 10mm 10mm 12mm 10mm; }
@page cover { margin: 0; @bottom-center { content: none; } @bottom-left { content: none; } }
html { font-family: 'DejaVu Sans', sans-serif; font-size: 10pt; line-height: 1.45; color: #212121; }
h1 { font-size: 20pt; border-bottom: 2px solid #1565c0; padding-bottom: 4pt; margin-top: 18pt; }
h2 { font-size: 15pt; color: #0d47a1; margin-top: 16pt; page-break-after: avoid; }
h3 { font-size: 12pt; color: #1565c0; margin-top: 12pt; page-break-after: avoid; }
h4 { font-size: 10.5pt; margin-top: 10pt; page-break-after: avoid; }
table { border-collapse: collapse; width: 100%; margin: 8pt 0; font-size: 8.8pt; page-break-inside: auto; }
tr { page-break-inside: avoid; }
th { background: #e8eef7; text-align: left; }
th, td { border: 0.6pt solid #b0bec5; padding: 3pt 5pt; vertical-align: top; }
code { font-family: 'DejaVu Sans Mono', monospace; font-size: 8.6pt; background: #f1f3f5; padding: 0 2pt; }
pre { background: #f1f3f5; padding: 6pt; font-size: 8.4pt; white-space: pre-wrap; border-left: 3pt solid #90a4ae; }
pre code { background: none; padding: 0; }
blockquote { border-left: 3pt solid #ef6c00; background: #fff6ea; margin: 8pt 0; padding: 4pt 8pt; }
.mark-ok { color: #2e7d32; font-weight: bold; }
.mark-tip { color: #ef6c00; font-weight: bold; }
.fig { page: fig; page-break-before: always; page-break-after: always; text-align: center; }
.fig img { width: 100%; max-height: 172mm; object-fit: contain; }
.fig p { font-size: 9pt; color: #455a64; margin: 3pt 0 0 0; }
.cover { page: cover; page-break-after: always; height: 297mm; background: #0d47a1; color: white;
  padding: 70mm 22mm 0 22mm; box-sizing: border-box; }
.cover h1 { font-size: 30pt; border: none; color: white; margin: 0 0 8mm 0; }
.cover .sub { font-size: 14pt; margin-bottom: 14mm; }
.cover .meta { font-size: 10.5pt; line-height: 1.7; }
.toc { page-break-after: always; }
.toc ul { list-style: none; padding-left: 0; }
.toc li { margin: 2pt 0; }
"""


def replace_symbols(text):
    for old, new in SYMBOL_REPLACEMENTS:
        text = text.replace(old, new)
    return text


def strip_local_links(html_text):
    return LOCAL_LINK_PATTERN.sub(r"\1", html_text)


def wrap_figures(html_text):
    """Put each figure and its caption in a block that CSS prints on a landscape page."""

    def _wrap(match):
        alt, src, caption = match.group(1), match.group(2), match.group(3) or ""
        return '<div class="fig"><img alt="%s" src="%s"/>%s</div>' % (alt, src, caption)

    return FIGURE_PATTERN.sub(_wrap, html_text)


def cover_html():
    authors = "<br/>".join(AUTHORS)
    return ('<div class="cover"><h1>%s</h1><div class="sub">%s</div>'
            '<div class="meta">%s<br/><br/>%s</div></div>' % (TITLE, SUBTITLE, COURSE, authors))


def build_html(markdown_text):
    converter = markdown.Markdown(extensions=["tables", "fenced_code", "sane_lists", "toc"],
                                  extension_configs={"toc": {"toc_depth": TOC_DEPTH}})
    body = converter.convert(replace_symbols(markdown_text))
    toc = '<div class="toc"><h1>Contenido</h1>%s</div>' % converter.toc
    return ("<html><head><meta charset='utf-8'><style>%s</style></head><body>%s%s%s</body></html>"
            % (CSS, cover_html(), toc, wrap_figures(strip_local_links(body))))


def main():
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    if not SOURCE_MD.is_file():
        LOGGER.error("missing %s", SOURCE_MD)
        return EXIT_ERROR
    html_text = build_html(SOURCE_MD.read_text(encoding="utf-8"))
    HTML(string=html_text, base_url=str(HARDWARE_DIR)).write_pdf(str(OUTPUT_PDF))
    LOGGER.info("wrote %s", OUTPUT_PDF)
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
