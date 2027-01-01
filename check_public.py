"""Checks every file in the whole git history before a push: python check_public.py "<game folder>" [private word ...]
Fails on binary or large files, unexpected file types, copies of game files, and private details."""
import hashlib, os, re, subprocess, sys
git = lambda *a, **k: subprocess.run(["git", *a], capture_output=True, check=True, **k).stdout
game, words = sys.argv[1], [w.lower().encode() for w in sys.argv[2:]]
bad = []; blobs = {}
for l in git("rev-list", "--all", "--objects").decode().splitlines():
    h, _, path = l.partition(" ")
    if path and git("cat-file", "-t", h).strip() == b"blob": blobs.setdefault(h, set()).add(path)
data = {h: git("cat-file", "blob", h) for h in blobs}
flat = lambda b: b.replace(b"\r", b"").replace(b"\xef\xbb\xbf", b"").strip()
mine = {hashlib.sha256(flat(d)).digest(): h for h, d in data.items()}; sizes = max(map(len, data.values())) * 2 + 4096; seen = 0
for root, _, files in os.walk(game):
    for f in files:
        p = os.path.join(root, f)
        if os.path.getsize(p) > sizes: continue
        seen += 1; h = mine.get(hashlib.sha256(flat(open(p, "rb").read())).digest())
        if h: bad.append(f"{blobs[h]} is the game's {p}")
# Pictures we drew ourselves, by their exact contents. The source of the client's icon is apworld/tools/icon.svg. Any other picture is refused.
ours = {"17982636a045ca0aa4a5034240233e9e69cfc487f849cc0dc661fc77495f2943", "2399640efe94148085df7567eb7cd959bbe3d4636ac85599e09ba832a0dedeb4", "c4b4a7af327b3e17883e8da6142717cd30e331a0ba3eb2df35f94bdaec0d40ca", "034d98ad4a1400d4521d51106084a5a708b4877479a5dd8f2ca1245604a970de"}
kinds = {".md", ".bat", ".py", ".h", ".cpp", ".ps1", ".txt", ".csv", ".json", ".sh", ".svg", ""}
private = re.compile(rb"[\w.+-]+@[\w-]+\.\w+|[a-z]:\\users\\(?!public)|/c/users/|gh[opsu]_\w{20}|github_pat_|7656119\d{10}|-----begin", re.I)
for h, d in data.items():
    n = blobs[h]
    if hashlib.sha256(d).hexdigest() in ours: continue
    if b"\0" in d: bad.append(f"{n} is binary")
    if len(d) > 200_000: bad.append(f"{n} is large: {len(d)}")
    if any(os.path.splitext(os.path.basename(x))[1].lower() not in kinds and x != ".gitignore" for x in n): bad.append(f"{n} has an unexpected type")
    for m in ([] if n == {'check_public.py'} else private.findall(d)):  # this file holds the patterns themselves
        bad.append(f"{n} contains {m!r}")
    for w in words:
        if w in d.lower(): bad.append(f"{n} contains a private word")
for l in set(git("log", "--all", "--format=%an <%ae>%n%cn <%ce>").decode().split("\n")):
    if l and not l.endswith("@users.noreply.github.com>"): bad.append(f"commit by {l}")
log = git("log", "--all", "--format=%B").lower()
bad += ["a commit message contains a private word" for w in words if w in log]
print(f"{len(blobs)} versions of {len(set().union(*blobs.values()))} files in history, compared with {seen} game files")
print("\n".join(bad) or "OK to publish"); sys.exit(bool(bad))
