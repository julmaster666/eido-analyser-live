"""Use only the current player-facing changelog section for release notes."""
import re
from pathlib import Path

tag = re.search(r'^#define VERSION "v([0-9.]+)', Path('windows/version.h').read_text(), re.M)[1]
version = tag.removesuffix('.0')
section = Path('CHANGELOG.md').read_text(encoding='utf-8').split('\n## ', 2)[1]
heading, _, notes = section.partition('\n')
if heading.strip() != version or not notes.strip():
    raise SystemExit(f'Add player-facing notes for {version} to CHANGELOG.md')
print(notes.strip())
