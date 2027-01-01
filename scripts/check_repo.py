#!/usr/bin/env python3
"""Repository consistency checks for the opengl-boilerplate repository.

Usage:
  python3 scripts/check_repo.py

The repository root is resolved from this file's location, so the script can
run from any directory. It checks:

  1. Markdown relative links and #anchors in README.md, CONTRIBUTING.md and
     Markdown under docs/, examples/ and tests/. External links (http, https,
     mailto and other URL schemes) are not fetched or checked.
  2. Markdown code-fence balance in the same files.
  3. Line endings: files under lib/gh/** use CRLF and every other text file
     uses LF. extlib/, build/, bin/, .git/ and .agent/ are skipped, as are
     binary files (NUL bytes or content that is not valid UTF-8).
  4. Trailing whitespace and tab characters in text files. Tabs are allowed
     only in the root Makefile, whose recipes need them.
  5. Line length at most 100 columns in C++/GLSL sources (.cpp, .hpp, .h,
     .vert, .frag); extlib/, build/ and bin/ are skipped.

Exit status is 0 when every check passes, 1 when any finding is reported, and
2 when the script cannot locate the repository root.
"""

from __future__ import annotations

import html
import os
import re
import sys
import urllib.parse
from pathlib import Path
from typing import Callable, NamedTuple

SKIP_DIRS = {'.git', '.agent', 'build', 'bin', 'extlib'}
MARKDOWN_DIRS = ('docs', 'examples', 'tests')
MARKDOWN_SUFFIXES = ('.md', '.markdown')
CODE_SUFFIXES = ('.cpp', '.hpp', '.h', '.vert', '.frag')
MAX_LINE_LENGTH = 100
TAB_ALLOWED_FILE = 'Makefile'

URL_SCHEME_RE = re.compile(r'^[A-Za-z][A-Za-z0-9+.-]*:')
FENCE_OPEN_RE = re.compile(r'^ {0,3}(`{3,}|~{3,})(.*)$')
ATX_HEADING_RE = re.compile(r'^ {0,3}(#{1,6})(?:[ \t]+(.*?))?[ \t]*$')
ATX_CLOSING_HASHES_RE = re.compile(r'[ \t]+#+[ \t]*$')
SETEXT_UNDERLINE_RE = re.compile(r'^ {0,3}(=+|-+)[ \t]*$')
REF_DEF_RE = re.compile(
  r'^ {0,3}\[([^\]]+)\]:[ \t]*(?:<([^>]+)>|(\S+))(?:[ \t]+.*)?$'
)
HTML_TAG_RE = re.compile(r'</?[A-Za-z][A-Za-z0-9-]*(?:\s[^<>]*)?/?>')
EXPLICIT_ANCHOR_RE = re.compile(r'\b(?:id|name)\s*=\s*["\']([^"\']+)["\']')
DEST_ESCAPE_RE = re.compile(r'\\([\\!"#$%&\'()*+,\-./:;<=>?@\[\]^_`{|}~ ])')
THEMATIC_BREAK_RE = re.compile(r'^([-*_])(?:[ \t]*\1){2,}[ \t]*$')
LIST_MARKER_RE = re.compile(r'^(?:[-*+]|\d+[.)])[ \t]')
LINE_ANCHOR_RE = re.compile(r'L\d+(?:-L\d+)?')


class Finding(NamedTuple):
  path: str
  line: int
  reason: str


class Check(NamedTuple):
  name: str
  detail: str
  findings: list[Finding]


class Link(NamedTuple):
  line: int
  dest: str
  label: str


class MarkdownAnalysis(NamedTuple):
  anchors: set[str]
  links: list[Link]
  unclosed_fences: list[tuple[int, str]]


def repo_rel(path: Path, root: Path) -> str:
  return path.relative_to(root).as_posix()


def collect_repo_files(root: Path) -> list[Path]:
  paths: list[Path] = []
  for dirpath, dirnames, filenames in os.walk(root):
    dirnames[:] = sorted(name for name in dirnames if name not in SKIP_DIRS)
    for filename in filenames:
      paths.append(Path(dirpath) / filename)
  return sorted(paths, key=lambda path: repo_rel(path, root))


def read_text_file(path: Path) -> str | None:
  """Return the decoded text of a file, or None when it looks binary."""
  try:
    data = path.read_bytes()
  except OSError:
    return None
  if b'\x00' in data:
    return None
  try:
    text = data.decode('utf-8')
  except UnicodeDecodeError:
    return None
  if text.startswith('\ufeff'):
    text = text[1:]
  return text


def scan_line_endings(text: str, expect_crlf: bool) -> tuple[list[str], int | None]:
  """Return line-ending problems and the first line number that has one."""
  crlf = 0
  lf_only = 0
  bare_cr = 0
  first_bad: int | None = None
  line_number = 1
  position = 0
  length = len(text)

  while position < length:
    newline = text.find('\n', position)
    if newline == -1:
      segment = text[position:]
      has_newline = False
      next_position = length
    else:
      segment = text[position:newline]
      has_newline = True
      next_position = newline + 1

    bad_here = False
    if has_newline:
      if segment.endswith('\r'):
        crlf += 1
        content = segment[:-1]
        if not expect_crlf:
          bad_here = True
      else:
        lf_only += 1
        content = segment
        if expect_crlf:
          bad_here = True
    else:
      content = segment

    trailing_cr = content.count('\r')
    if trailing_cr:
      bare_cr += trailing_cr
      bad_here = True

    if bad_here and first_bad is None:
      first_bad = line_number
    line_number += 1
    position = next_position

  issues: list[str] = []
  if expect_crlf:
    if lf_only:
      issues.append(f'{lf_only} bare LF line ending(s)')
    if bare_cr:
      issues.append(f'{bare_cr} bare CR character(s)')
  else:
    if crlf:
      issues.append(f'{crlf} CRLF line ending(s)')
    if bare_cr:
      issues.append(f'{bare_cr} bare CR character(s)')
  return issues, first_bad


def mask_nonprose(line: str, in_comment: bool) -> tuple[str, bool]:
  """Blank out inline code spans and HTML comments, preserving length."""
  chars = list(line)
  length = len(line)
  index = 0
  while index < length:
    if in_comment:
      end = line.find('-->', index)
      if end == -1:
        for pos in range(index, length):
          chars[pos] = ' '
        return ''.join(chars), True
      for pos in range(index, end + 3):
        chars[pos] = ' '
      index = end + 3
      in_comment = False
      continue

    char = line[index]
    if char == '\\' and index + 1 < length:
      index += 2
      continue
    if char == '`':
      run_end = index
      while run_end < length and line[run_end] == '`':
        run_end += 1
      run_length = run_end - index
      cursor = run_end
      close = -1
      while cursor < length:
        if line[cursor] == '`':
          tick_end = cursor
          while tick_end < length and line[tick_end] == '`':
            tick_end += 1
          if tick_end - cursor == run_length:
            close = tick_end
            break
          cursor = tick_end
        else:
          cursor += 1
      if close != -1:
        for pos in range(index, close):
          chars[pos] = ' '
        index = close
        continue
      index = run_end
      continue
    if line.startswith('<!--', index):
      end = line.find('-->', index + 4)
      if end == -1:
        for pos in range(index, length):
          chars[pos] = ' '
        return ''.join(chars), True
      for pos in range(index, end + 3):
        chars[pos] = ' '
      index = end + 3
      continue
    index += 1
  return ''.join(chars), in_comment


def split_markdown_lines(
  text: str,
) -> tuple[list[tuple[int, str, str]], list[tuple[int, str]]]:
  """Return visible lines and unclosed fences.

  Visible lines are (line_number, raw_line, masked_line) tuples for lines
  outside fenced code blocks and HTML comments.
  """
  visible: list[tuple[int, str, str]] = []
  unclosed: list[tuple[int, str]] = []
  fence_char = ''
  fence_length = 0
  fence_line = 0
  fence_marker = ''
  in_comment = False

  for lineno, raw in enumerate(text.split('\n'), start=1):
    line = raw[:-1] if raw.endswith('\r') else raw
    if fence_char:
      closer = re.match(
        r'^ {0,3}' + re.escape(fence_char) + '{' + str(fence_length) + r',}[ \t]*$',
        line,
      )
      if closer is not None:
        fence_char = ''
        fence_length = 0
      continue
    if in_comment:
      masked, in_comment = mask_nonprose(line, True)
      visible.append((lineno, line, masked))
      continue
    opener = FENCE_OPEN_RE.match(line)
    if opener is not None and not (opener.group(1)[0] == '`' and '`' in opener.group(2)):
      fence_char = opener.group(1)[0]
      fence_length = len(opener.group(1))
      fence_line = lineno
      fence_marker = opener.group(1)
      continue
    masked, in_comment = mask_nonprose(line, False)
    visible.append((lineno, line, masked))

  if fence_char:
    unclosed.append((fence_line, fence_marker))
  return visible, unclosed


def strip_inline_markdown(text: str) -> str:
  """Reduce heading text to the readable text GitHub turns into a slug."""
  code_spans: list[str] = []

  def replace_code(match: re.Match[str]) -> str:
    code_spans.append(match.group(2))
    return f'\x00{len(code_spans) - 1}\x00'

  text = re.sub(r'(`+)(.+?)\1', replace_code, text)
  text = re.sub(r'<!--.*?-->', '', text)
  text = re.sub(r'!\[([^\]]*)\]\([^)]*\)', r'\1', text)
  text = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text)
  text = HTML_TAG_RE.sub('', text)
  text = html.unescape(text)
  text = re.sub(r'[*~]', '', text)
  for index, code in enumerate(code_spans):
    text = text.replace(f'\x00{index}\x00', code)
  return text


def slugify_heading(text: str) -> str:
  plain = strip_inline_markdown(text).strip().lower()
  plain = re.sub(r'[^\w\s-]', '', plain)
  return re.sub(r'\s', '-', plain)


def is_setext_heading_text(raw: str, masked: str) -> bool:
  stripped = masked.strip()
  if not stripped:
    return False
  if raw.startswith('    ') or raw.startswith('\t'):
    return False
  if stripped.startswith(('#', '>', '|', '<', '```', '~~~')):
    return False
  if LIST_MARKER_RE.match(stripped):
    return False
  if THEMATIC_BREAK_RE.match(stripped):
    return False
  if REF_DEF_RE.match(raw):
    return False
  return True


def extract_anchors(visible: list[tuple[int, str, str]]) -> set[str]:
  anchors: set[str] = set()
  used_slugs: set[str] = set()
  heading_lines: set[int] = set()

  def add_heading(raw_text: str) -> None:
    slug = slugify_heading(raw_text)
    if not slug:
      return
    candidate = slug
    suffix = 1
    while candidate in used_slugs:
      candidate = f'{slug}-{suffix}'
      suffix += 1
    used_slugs.add(candidate)
    anchors.add(candidate)

  for index, (lineno, raw, masked) in enumerate(visible):
    if masked.strip():
      atx = ATX_HEADING_RE.match(raw)
      if atx is not None:
        heading_text = ATX_CLOSING_HASHES_RE.sub('', atx.group(2) or '')
        add_heading(heading_text)
    if index > 0 and lineno == visible[index - 1][0] + 1:
      _, parent_raw, parent_masked = visible[index - 1]
      if index - 1 not in heading_lines and SETEXT_UNDERLINE_RE.match(masked):
        if is_setext_heading_text(parent_raw, parent_masked):
          add_heading(parent_raw.strip())
          heading_lines.add(index - 1)
    for match in EXPLICIT_ANCHOR_RE.finditer(masked):
      anchors.add(match.group(1))
  return anchors


def normalize_label(label: str) -> str:
  return ' '.join(label.split()).casefold()


def find_matching_bracket(text: str, start: int) -> int:
  depth = 0
  index = start
  length = len(text)
  while index < length:
    char = text[index]
    if char == '\\':
      index += 2
      continue
    if char == '[':
      depth += 1
    elif char == ']':
      depth -= 1
      if depth == 0:
        return index
    index += 1
  return -1


def parse_inline_destination(text: str, start: int) -> tuple[str, int] | None:
  """Parse a Markdown inline link destination starting after '('."""
  length = len(text)
  index = start
  while index < length and text[index] in ' \t':
    index += 1

  if index < length and text[index] == '<':
    close_angle = text.find('>', index + 1)
    if close_angle == -1:
      return None
    dest = text[index + 1:close_angle]
    index = close_angle + 1
  else:
    depth = 0
    begin = index
    while index < length:
      char = text[index]
      if char == '\\' and index + 1 < length:
        index += 2
        continue
      if char == '(':
        depth += 1
      elif char == ')':
        if depth == 0:
          break
        depth -= 1
      elif char in ' \t' and depth == 0:
        break
      index += 1
    dest = text[begin:index]

  cursor = index
  while cursor < length and text[cursor] in ' \t':
    cursor += 1
  if cursor < length and text[cursor] in '"\'':
    quote = text[cursor]
    cursor += 1
    while cursor < length:
      if text[cursor] == '\\':
        cursor += 2
        continue
      if text[cursor] == quote:
        cursor += 1
        break
      cursor += 1
    index = cursor
  elif cursor < length and text[cursor] == '(':
    cursor += 1
    depth = 1
    while cursor < length and depth:
      if text[cursor] == '\\':
        cursor += 2
        continue
      if text[cursor] == '(':
        depth += 1
      elif text[cursor] == ')':
        depth -= 1
      cursor += 1
    index = cursor
  else:
    index = cursor

  while index < length and text[index] in ' \t':
    index += 1
  if index < length and text[index] == ')':
    return dest, index + 1
  return None


def extract_line_links(text: str, lineno: int, refs: dict[str, str]) -> list[Link]:
  links: list[Link] = []
  index = 0
  length = len(text)
  while index < length:
    char = text[index]
    if char == '\\':
      index += 2
      continue
    if char != '[':
      index += 1
      continue

    close = find_matching_bracket(text, index)
    if close == -1:
      index += 1
      continue
    label = text[index + 1:close]
    after = close + 1

    if after < length and text[after] == '(':
      parsed = parse_inline_destination(text, after + 1)
      if parsed is not None:
        dest, end = parsed
        links.append(Link(lineno, dest, label))
        index = end
        continue
      index = close + 1
      continue

    if after < length and text[after] == '[':
      close_ref = find_matching_bracket(text, after)
      if close_ref != -1:
        ref_label = text[after + 1:close_ref]
        key = normalize_label(ref_label if ref_label.strip() else label)
        if key in refs:
          links.append(Link(lineno, refs[key], label))
        index = close_ref + 1
        continue

    key = normalize_label(label)
    if key in refs:
      links.append(Link(lineno, refs[key], label))
      index = close + 1
      continue
    index += 1
  return links


def parse_reference_definitions(
  visible: list[tuple[int, str, str]],
) -> tuple[dict[str, str], list[Link], set[int]]:
  refs: dict[str, str] = {}
  definitions: list[Link] = []
  definition_lines: set[int] = set()
  for lineno, raw, masked in visible:
    if not masked.strip():
      continue
    match = REF_DEF_RE.match(raw)
    if match is None:
      continue
    label = match.group(1)
    dest = match.group(2) if match.group(2) is not None else match.group(3)
    definition_lines.add(lineno)
    definitions.append(Link(lineno, dest, label))
    key = normalize_label(label)
    if key not in refs:
      refs[key] = dest
  return refs, definitions, definition_lines


def analyze_markdown(text: str) -> MarkdownAnalysis:
  visible, unclosed_fences = split_markdown_lines(text)
  refs, definitions, definition_lines = parse_reference_definitions(visible)
  anchors = extract_anchors(visible)
  links: list[Link] = []
  for lineno, _, masked in visible:
    if lineno in definition_lines:
      continue
    links.extend(extract_line_links(masked, lineno, refs))
  links.extend(definitions)
  links.sort(key=lambda link: link.line)
  return MarkdownAnalysis(anchors=anchors, links=links, unclosed_fences=unclosed_fences)


def discover_markdown_files(root: Path) -> list[Path]:
  found: set[Path] = set()
  for path in root.glob('*.md'):
    if path.is_file():
      found.add(path)
  for dirname in MARKDOWN_DIRS:
    base = root / dirname
    if not base.is_dir():
      continue
    for path in base.rglob('*.md'):
      rel = path.relative_to(root)
      if any(part in SKIP_DIRS for part in rel.parts):
        continue
      if path.is_file():
        found.add(path)
  return sorted(found, key=lambda path: repo_rel(path, root))


def is_external_destination(dest: str) -> bool:
  return dest.startswith('//') or URL_SCHEME_RE.match(dest) is not None


def unescape_destination(dest: str) -> str:
  return DEST_ESCAPE_RE.sub(r'\1', dest)


def validate_link(
  root: Path,
  md_path: Path,
  rel: str,
  link: Link,
  anchors_for: Callable[[Path], set[str]],
) -> Finding | None:
  dest = unescape_destination(link.dest.strip())
  path_part, _, anchor = dest.partition('#')
  path_part = path_part.split('?', 1)[0]
  anchor = urllib.parse.unquote(anchor)

  if path_part == '':
    target = md_path.resolve()
  else:
    raw_path = urllib.parse.unquote(path_part)
    if raw_path.startswith('/'):
      candidate = root / raw_path.lstrip('/')
    else:
      candidate = md_path.parent / raw_path
    target = candidate.resolve()
    try:
      target.relative_to(root)
    except ValueError:
      return Finding(rel, link.line, f"link '{dest}' points outside the repository")
    if not target.exists():
      return Finding(rel, link.line, f"broken link '{dest}': target does not exist")

  if not anchor:
    return None
  if not (target.is_file() and target.suffix.lower() in MARKDOWN_SUFFIXES):
    return None
  if LINE_ANCHOR_RE.fullmatch(anchor):
    return None
  target_rel = repo_rel(target, root)
  if anchor not in anchors_for(target):
    return Finding(
      rel,
      link.line,
      f"unknown anchor '#{anchor}' in '{target_rel}' (no matching heading or id)",
    )
  return None


def check_markdown(root: Path, text_by_path: dict[Path, str]) -> list[Check]:
  md_paths = discover_markdown_files(root)
  link_findings: list[Finding] = []
  fence_findings: list[Finding] = []
  analyses: dict[Path, MarkdownAnalysis] = {}
  anchor_cache: dict[Path, set[str]] = {}
  link_count = 0
  external_count = 0

  for path in md_paths:
    rel = repo_rel(path, root)
    text = text_by_path.get(path)
    if text is None:
      link_findings.append(Finding(rel, 1, 'Markdown file is not valid UTF-8 text'))
      continue
    analyses[path.resolve()] = analyze_markdown(text)

  def anchors_for(target: Path) -> set[str]:
    resolved = target.resolve()
    if resolved not in anchor_cache:
      analysis = analyses.get(resolved)
      if analysis is None:
        text = read_text_file(resolved)
        analysis = analyze_markdown(text) if text is not None else None
      anchor_cache[resolved] = analysis.anchors if analysis is not None else set()
    return anchor_cache[resolved]

  for path in md_paths:
    rel = repo_rel(path, root)
    analysis = analyses.get(path.resolve())
    if analysis is None:
      continue
    for line, marker in analysis.unclosed_fences:
      fence_findings.append(
        Finding(rel, line, f"unclosed code fence (opened with '{marker}')")
      )
    for link in analysis.links:
      dest = link.dest.strip()
      if not dest:
        continue
      link_count += 1
      if is_external_destination(dest):
        external_count += 1
        continue
      finding = validate_link(root, path, rel, link, anchors_for)
      if finding is not None:
        link_findings.append(finding)

  return [
    Check(
      'markdown links and anchors',
      f'{len(md_paths)} files, {link_count} links, {external_count} external skipped',
      link_findings,
    ),
    Check('markdown code fences', f'{len(md_paths)} files', fence_findings),
  ]


def check_line_endings(
  root: Path, text_files: list[tuple[Path, str]], binary_count: int,
) -> Check:
  findings: list[Finding] = []
  lib_gh_count = 0
  for path, text in text_files:
    rel = repo_rel(path, root)
    expect_crlf = rel.startswith('lib/gh/')
    if expect_crlf:
      lib_gh_count += 1
    issues, first_line = scan_line_endings(text, expect_crlf)
    if issues:
      expected = 'CRLF under lib/gh/**' if expect_crlf else 'LF'
      findings.append(
        Finding(rel, first_line or 1, f"expected {expected}; found " + ', '.join(issues))
      )
  detail = (
    f'{len(text_files)} text files, {lib_gh_count} under lib/gh/** expected CRLF; '
    f'{binary_count} binary skipped'
  )
  return Check('line endings', detail, findings)


def check_whitespace(root: Path, text_files: list[tuple[Path, str]]) -> Check:
  findings: list[Finding] = []
  for path, text in text_files:
    rel = repo_rel(path, root)
    allow_tabs = rel == TAB_ALLOWED_FILE
    for lineno, raw in enumerate(text.split('\n'), start=1):
      line = raw[:-1] if raw.endswith('\r') else raw
      issues: list[str] = []
      if line != line.rstrip(' \t'):
        issues.append('trailing whitespace')
      if not allow_tabs and '\t' in line:
        issues.append('tab character')
      if issues:
        findings.append(Finding(rel, lineno, ', '.join(issues)))
  detail = f'{len(text_files)} text files; tabs allowed only in Makefile'
  return Check('trailing whitespace and tabs', detail, findings)


def check_code_line_length(root: Path, text_files: list[tuple[Path, str]]) -> Check:
  findings: list[Finding] = []
  code_files = 0
  for path, text in text_files:
    if path.suffix.lower() not in CODE_SUFFIXES:
      continue
    code_files += 1
    rel = repo_rel(path, root)
    for lineno, raw in enumerate(text.split('\n'), start=1):
      line = raw[:-1] if raw.endswith('\r') else raw
      if len(line) > MAX_LINE_LENGTH:
        findings.append(
          Finding(
            rel, lineno, f'line is {len(line)} columns (maximum {MAX_LINE_LENGTH})'
          )
        )
  detail = f'{code_files} C++/GLSL files'
  return Check(f'code line length <= {MAX_LINE_LENGTH}', detail, findings)


def main() -> int:
  root = Path(__file__).resolve().parent.parent
  if not (root / 'README.md').is_file() and not (root / 'lib' / 'gh').is_dir():
    print(f'check_repo: {root} does not look like the repository root', file=sys.stderr)
    return 2

  text_files: list[tuple[Path, str]] = []
  text_by_path: dict[Path, str] = {}
  binary_count = 0
  for path in collect_repo_files(root):
    text = read_text_file(path)
    if text is None:
      binary_count += 1
      continue
    text_files.append((path, text))
    text_by_path[path] = text

  checks: list[Check] = check_markdown(root, text_by_path)
  checks.append(check_line_endings(root, text_files, binary_count))
  checks.append(check_whitespace(root, text_files))
  checks.append(check_code_line_length(root, text_files))

  findings: set[Finding] = set()
  failed_checks = 0
  print(f'Repository checks: {root}')
  for check in checks:
    unique_findings = sorted(set(check.findings))
    findings.update(unique_findings)
    status = 'PASS'
    suffix = ''
    if unique_findings:
      status = 'FAIL'
      failed_checks += 1
      count = len(unique_findings)
      suffix = f" - {count} finding{'s' if count != 1 else ''}"
    print(f'  {status}  {check.name} ({check.detail}){suffix}')

  if findings:
    ordered = sorted(findings)
    print()
    print('Findings:')
    for finding in ordered:
      print(f'  {finding.path}:{finding.line}: {finding.reason}')
    plural = 'findings' if len(ordered) != 1 else 'finding'
    print()
    print(
      f'Result: FAIL ({failed_checks} of {len(checks)} checks failed; '
      f'{len(ordered)} {plural})'
    )
    return 1

  print()
  print(f'Result: PASS ({len(checks)} checks)')
  return 0


if __name__ == '__main__':
  sys.exit(main())
