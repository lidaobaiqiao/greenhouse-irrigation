"""将当前设计 Markdown 生成为离线 HTML；使用已安装 Markdown 包的 Python。"""
from pathlib import Path
import html
import re
import markdown


def main():
    root = Path(__file__).resolve().parents[1]
    source = root / "docs/当前设计与实现_V9.md"
    destination = source.with_suffix(".html")
    text = source.read_text(encoding="utf-8")
    title = text.splitlines()[0].removeprefix("# ")
    renderer = markdown.Markdown(
        extensions=["tables", "fenced_code", "toc"],
        extension_configs={"toc": {"toc_depth": "2-2"}},
    )
    content = renderer.convert(text)
    content = re.sub(r"<h1\b[^>]*>.*?</h1>", "", content, count=1, flags=re.S)
    template = """<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>__TITLE__</title><style>
:root{color-scheme:light;font-family:"Microsoft YaHei",system-ui,sans-serif;color:#22352c;background:#f4f6f3}
*{box-sizing:border-box}body{margin:0;font-size:15px;line-height:1.85}
header{background:#173f30;color:#fff;padding:34px max(24px,calc((100vw - 1180px)/2)) 30px}
header p{margin:0;color:#c0d9cb;font-size:13px;letter-spacing:1px}
header h1{font-size:29px;line-height:1.5;margin:10px 0 12px;font-weight:650}
.tag{display:inline-block;padding:4px 12px;border:1px solid #638474;border-radius:16px;color:#e3efe7;font-size:12px}
.layout{max-width:1228px;margin:30px auto;display:grid;grid-template-columns:230px minmax(0,1fr);gap:25px;padding:0 24px}
nav{position:sticky;top:20px;align-self:start;font-size:13px;color:#596e60;border-left:3px solid #cddbd1;padding:0 12px}
nav strong{display:block;font-size:12px;letter-spacing:2px;margin:0 0 10px}nav ul{list-style:none;padding:0;margin:0}nav li{margin:8px 0;line-height:1.7}
nav a{color:inherit;text-decoration:none}nav a:hover{color:#087148}
article{min-width:0;background:#fff;border:1px solid #dee6dd;border-radius:12px;padding:25px 32px 40px}
article>p:first-child{font-size:13px;color:#708274;margin-top:0}
h2{font-size:22px;color:#184d35;border-bottom:1px solid #dce7db;padding-bottom:8px;margin:36px 0 18px;scroll-margin-top:20px}
h2:first-of-type{margin-top:20px}h3{font-size:17px;margin-top:25px}
p{margin:13px 0}a{color:#156d4a;text-underline-offset:3px;overflow-wrap:anywhere}
table{border-collapse:collapse;width:100%;font-size:13px;line-height:1.8;margin:18px 0}
th,td{border:1px solid #dce4da;padding:9px 11px;text-align:left;vertical-align:top;overflow-wrap:anywhere}
th{background:#edf4ed;color:#224e36;font-weight:600}tbody tr:nth-child(even){background:#fafcf8}
code{font:12.5px/1.8 Consolas,monospace;background:#edf2ec;border-radius:3px;padding:2px 4px;overflow-wrap:anywhere}
pre{background:#edf3ed;padding:18px;overflow:auto;border-radius:8px;line-height:1.65}pre code{padding:0;white-space:pre;background:none}
li{margin:7px 0}footer{max-width:1180px;padding:0 24px 35px;margin:auto;color:#768577;font-size:12px}
@media(max-width:850px){.layout{display:block;margin-top:20px;padding:0 14px}nav{position:static;margin:0 0 20px}article{padding:18px}header{padding:26px 22px}header h1{font-size:25px}table{font-size:12px}th,td{padding:7px}}
@media print{nav,footer{display:none}header{background:#fff;color:#111;padding:0}header p{color:#555}.tag{color:#222}.layout{display:block;padding:0;margin:15px 0}article{border:0;padding:0}h2{break-after:avoid}tr{break-inside:avoid}body{background:#fff}a{color:#111}}
</style></head><body>
<header><p>GREENHOUSE / 当前设计基线 · 2026-12-09</p><h1>__TITLE__</h1>
<span class="tag">正常控制已实测 · 机械与自动灌溉待整合</span></header>
<main class="layout"><nav aria-label="目录"><strong>阅读目录</strong>__TOC__</nav><article>__CONTENT__</article></main>
<footer>由当前设计与实现_V9.md生成。旧版本与证据记录保留在项目目录，本文不修改固件或设备状态。</footer>
</body></html>"""
    destination.write_text(
        template.replace("__TITLE__", html.escape(title))
        .replace("__TOC__", renderer.toc)
        .replace("__CONTENT__", content),
        encoding="utf-8",
    )
    print(destination)


if __name__ == "__main__":
    main()
