"""Memeriksa tautan Markdown lokal dan melaporkan klaim untuk tinjauan manual."""

from difflib import unified_diff
import re
from pathlib import Path
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parents[1]
LINK_RE = re.compile(r"(?<!!)\[[^\]]*\]\((.*?)\)")
REFERENCE_RE = re.compile(r"^\s*\[(?!\^)[^\]]+\]:\s*(\S+)", re.MULTILINE)
LINE_ANCHOR_RE = re.compile(r"^L(\d+)$")
CLAIM_RE = re.compile(r"\b(?:lulus|terverifikasi|berfungsi|aman)\b", re.IGNORECASE)


def instruction_parity_diff(root=None):
    if root is None:
        root = ROOT
    agents_path = root / "AGENTS.md"
    copy_path = root / ".github" / "copilot-instructions.md"
    agents = agents_path.read_text(encoding="utf-8", errors="replace")
    copy = copy_path.read_text(encoding="utf-8", errors="replace")
    normalized_copy = copy.replace("../docs/", "docs/")
    return list(
        unified_diff(
            agents.splitlines(keepends=True),
            normalized_copy.splitlines(keepends=True),
            fromfile="AGENTS.md",
            tofile=".github/copilot-instructions.md (normalized)",
        )
    )


def markdown_files():
    for path in ROOT.rglob("*.md"):
        relative = path.relative_to(ROOT)
        if ".git" in relative.parts or any(
            part in {"build", "bin", "obj"} for part in relative.parts
        ):
            continue
        if relative.parts[:2] == ("docs", "legacy-esp32"):
            continue
        yield path


def link_destination(raw):
    raw = raw.strip()
    if raw.startswith("<"):
        closing = raw.find(">")
        return raw[1:closing] if closing >= 0 else raw
    return raw.split()[0] if raw else ""


def check_link(source, line_number, destination):
    if not destination:
        return None

    parsed = urlsplit(destination)
    if parsed.scheme or parsed.netloc:
        return None

    target_path = unquote(parsed.path)
    resolved = (source.parent / target_path).resolve() if target_path else source.resolve()
    if not resolved.exists():
        return f"{source.relative_to(ROOT).as_posix()}:{line_number}: tautan rusak: {destination}"

    anchor_match = LINE_ANCHOR_RE.fullmatch(parsed.fragment)
    if anchor_match:
        line = int(anchor_match.group(1))
        if not resolved.is_file() or line > len(resolved.read_text(
            encoding="utf-8", errors="replace"
        ).splitlines()):
            return (
                f"{source.relative_to(ROOT).as_posix()}:{line_number}: "
                f"jangkar baris rusak: {destination}"
            )
    return None


def main():
    broken = []
    for source in markdown_files():
        text = source.read_text(encoding="utf-8", errors="replace")
        for line_number, line in enumerate(text.splitlines(), 1):
            if CLAIM_RE.search(line):
                print(f"CLAIM {source.relative_to(ROOT).as_posix()}:{line_number}: {line}")

        links = []
        links.extend((match.start(), match.group(1)) for match in LINK_RE.finditer(text))
        links.extend((match.start(), match.group(1)) for match in REFERENCE_RE.finditer(text))
        for position, raw_target in links:
            line_number = text.count("\n", 0, position) + 1
            problem = check_link(source, line_number, link_destination(raw_target))
            if problem:
                broken.append(problem)

    for problem in broken:
        print(f"BROKEN {problem}")
    parity_diff = instruction_parity_diff()
    if parity_diff:
        print("INSTRUCTION PARITY ERROR: AGENTS.md differs from its .github copy")
        print("".join(parity_diff), end="")
    print(f"tautan relatif rusak: {len(broken)}")
    return 1 if broken or parity_diff else 0


if __name__ == "__main__":
    raise SystemExit(main())
