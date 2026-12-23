"""Check tracked files for packaging mistakes. This is a limited credential check."""
import re
import subprocess
from pathlib import Path
from xml.etree import ElementTree

import yaml

root = Path(__file__).resolve().parents[1]
files = subprocess.check_output(["git", "ls-files", "-z"], cwd=root).decode().split("\0")
tracked = {(root / name).resolve() for name in files if name}
errors = []
credentials = re.compile(
    r"-----BEGIN [A-Z ]*PRIVATE KEY-----|(?:ghp_|github_pat_)[a-zA-Z0-9_]{20,}"
    r"|eyJ[\w-]{15,}\.[\w-]+\.[\w-]+|[A-Za-z0-9+/]{43}="
)
for path in sorted(tracked):
    name = path.relative_to(root)
    if path.name in {"secrets.yaml", "secrets.yml", ".env"} or path.suffix in {
        ".bin", ".elf", ".pem", ".key", ".log"
    }:
        errors.append(f"{name}: private or generated file")
        continue
    text = path.read_text()
    if credentials.search(text):
        errors.append(f"{name}: possible credential")
    if path.suffix == ".md":
        for target in re.findall(r"\]\(([^)#]+)", text):
            if not target.startswith("https://") and (path.parent / target).resolve() not in tracked:
                errors.append(f"{name}: unresolved local link to {target}")
    if path.suffix == ".svg":
        ElementTree.fromstring(text)
    if path.parent.name == "home-assistant" and path.suffix == ".yaml":
        yaml.safe_load(text)
if errors:
    raise SystemExit("\n".join(errors))
print(f"Checked {len(tracked)} tracked files")
