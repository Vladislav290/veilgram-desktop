"""Text formatting. Entity offsets are in UTF-16 units, as Telegram wants."""
import html.parser
import re

_MARKS = (("```", "pre"), ("**", "bold"), ("__", "italic"), ("~~", "strike"), ("||", "spoiler"), ("`", "code"), ("*", "italic"))
_TAGS = {
    "b": "bold", "strong": "bold", "i": "italic", "em": "italic", "u": "underline", "ins": "underline",
    "s": "strike", "strike": "strike", "del": "strike", "code": "code", "pre": "pre",
    "blockquote": "blockquote", "tg-spoiler": "spoiler", "spoiler": "spoiler",
}
_LINK = re.compile(r"\[([^\]\n]+)\]\(([^)\s]+)\)")


def _length(text):
    return len(text.encode("utf-16-le")) // 2


def _entity(kind, start, end, **extra):
    return {"type": kind, "offset": start, "length": end - start, **extra}


def parse_markdown(text):
    result, entities, opened = "", [], {}
    at = 0
    while at < len(text):
        if text[at] == "\\" and at + 1 < len(text) and text[at + 1] in "*_~|`[]()\\":
            result += text[at + 1]
            at += 2
            continue
        raw = "pre" in opened or "code" in opened
        link = None if raw else _LINK.match(text, at)
        if link:
            start = _length(result)
            result += link[1]
            entities.append(_entity("text_link", start, _length(result), url=link[2]))
            at = link.end()
            continue
        for mark, kind in _MARKS:
            if not text.startswith(mark, at) or (raw and kind not in opened):
                continue
            if opened.get(kind, (None, mark))[1] != mark:
                continue
            if kind in opened:
                start = opened.pop(kind)[0]
                if _length(result) > start:
                    entities.append(_entity(kind, start, _length(result)))
            elif text.find(mark, at + len(mark)) > 0:
                opened[kind] = (_length(result), mark)
            else:
                continue
            at += len(mark)
            break
        else:
            result += text[at]
            at += 1
    return result, sorted(entities, key=lambda e: (e["offset"], -e["length"]))


class _Html(html.parser.HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.text, self.entities, self.stack = "", [], []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "br":
            self.text += "\n"
        elif tag == "a" and attrs.get("href"):
            self.stack.append((tag, "text_link", _length(self.text), {"url": attrs["href"]}))
        elif tag in _TAGS:
            self.stack.append((tag, _TAGS[tag], _length(self.text), {}))

    def handle_endtag(self, tag):
        for i in reversed(range(len(self.stack))):
            if self.stack[i][0] == tag:
                _, kind, start, extra = self.stack.pop(i)
                if _length(self.text) > start:
                    self.entities.append(_entity(kind, start, _length(self.text), **extra))
                return

    def handle_data(self, data):
        self.text += data


def parse_html(text):
    parser = _Html()
    parser.feed(text)
    parser.close()
    return parser.text, sorted(parser.entities, key=lambda e: (e["offset"], -e["length"]))