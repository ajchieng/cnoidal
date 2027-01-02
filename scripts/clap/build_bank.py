"""Build ASK's sound map, Assets/Assist/clap-bank.bin (Source/Assist/SoundSearch.h).

usage: python -I build_bank.py <dump folder> <head.npz> <out.bin> [--model laion/clap-htsat-unfused]

  dump folder: what `CnoidalTool ask-bench clapdump <dump>` wrote (bank.jsonl with each sound's
               name, category, notes, tags and fingerprint; wav/<i>-{c3,low,chord}.wav)
  head.npz:    CLAP's pooler and projection, from export_text_encoder.py

What goes in: CLAP's head (so ASK can turn the text half's first-token output into CLAP's text
vector), an adapter trained here on the bank's own words (name, notes, tags) against its sounds,
and every factory sound's vector: CLAP's audio half on three renders (C3 held, C2 held, a minor
seventh chord), averaged, unit length. Large arrays are float16. Rebuild whenever the bank's sounds
or notes change: a sound whose fingerprint no longer matches is searched by words alone.
"""
import argparse, json, os, re, struct
import numpy as np, soundfile as sf, torch
from transformers import ClapModel, ClapProcessor

ap = argparse.ArgumentParser()
ap.add_argument("dump"); ap.add_argument("head"); ap.add_argument("out")
ap.add_argument("--model", default="laion/clap-htsat-unfused")
a = ap.parse_args()
torch.set_num_threads(4)
torch.manual_seed(0)

bank = [json.loads(l) for l in open(os.path.join(a.dump, "bank.jsonl"))]
assert all("fingerprint" in b for b in bank), "bank.jsonl has no fingerprints: rebuild the dump with this tool"
model, proc = ClapModel.from_pretrained(a.model).eval(), ClapProcessor.from_pretrained(a.model)

# ---- every factory sound, heard ----------------------------------------------------------------
audio = np.zeros((len(bank), 512), np.float32)
for probe in ("c3", "low", "chord"):
    for s in range(0, len(bank), 16):
        batch = [sf.read(os.path.join(a.dump, "wav", f"{b['i']}-{probe}.wav"), dtype="float32")[0].mean(axis=1) for b in bank[s:s + 16]]
        with torch.no_grad():
            e = model.get_audio_features(**proc(audio=batch, sampling_rate=48000, return_tensors="pt"))
        e = getattr(e, "pooler_output", e)
        audio[s:s + len(batch)] += torch.nn.functional.normalize(e, dim=-1).numpy()
audio /= np.linalg.norm(audio, axis=1, keepdims=True)
print("heard", len(bank), "sounds")

# ---- the adapter, on the bank's own words --------------------------------------------------------
def first_sentence(text):
    m = re.match(r"(.+?[.!?])(\s|$)", text.strip())
    return m.group(1) if m else text.strip()

eligible = [i for i, b in enumerate(bank) if b["category"] != "Templates" and b["name"] != "Init"]
texts, of = [], []
for i in eligible:
    b = bank[i]
    tags = [t.replace("-", " ") for t in b.get("tags", [])]
    for t in dict.fromkeys(x for x in (b["name"], f"{b['name']}, {b['category'].lower()}", first_sentence(b.get("notes", "")),
                                       b.get("notes", ""), f"{b['category'].lower()}: {', '.join(tags)}", ", ".join(tags[:6])) if x and x.strip()):
        texts.append(t); of.append(i)
with torch.no_grad():
    T = []
    for s in range(0, len(texts), 64):
        e = model.get_text_features(**proc(text=texts[s:s + 64], return_tensors="pt", padding=True, truncation=True))
        T.append(torch.nn.functional.normalize(getattr(e, "pooler_output", e), dim=-1))
    T = torch.cat(T)
col = {s: k for k, s in enumerate(eligible)}
y = torch.tensor([col[s] for s in of])
A = torch.tensor(audio[eligible])
W = torch.zeros(512, 512, requires_grad=True); bias = torch.zeros(512, requires_grad=True)
opt = torch.optim.Adam([W, bias], lr=1e-3)
for _ in range(100):                                    # the settings reports/ask-clap-hybrid chose on held-out sounds
    opt.zero_grad()
    t = torch.nn.functional.normalize(T + T @ W.T + bias, dim=-1)
    loss = torch.nn.functional.cross_entropy(50.0 * t @ A.T, y) + 0.01 * (W ** 2).sum()
    loss.backward(); opt.step()
print(f"adapter trained on {len(texts)} texts of {len(eligible)} sounds (loss {loss.item():.3f})")

# ---- the file ---------------------------------------------------------------------------------------
H = np.load(a.head)
def arr(x, half):
    x = np.ascontiguousarray(np.asarray(x, np.float32).ravel())
    return struct.pack("<II", 1 if half else 0, x.size) + (x.astype("<f2") if half else x.astype("<f4")).tobytes()
def txt(s):
    b = s.encode("utf-8"); return struct.pack("<I", len(b)) + b
out = bytearray(b"CNCLAPB1") + struct.pack("<IIII", 1, H["pooler_w"].shape[1], 512, len(bank)) + txt(a.model)
out += arr(H["pooler_w"], True) + arr(H["pooler_b"], False) + arr(H["proj1_w"], True) + arr(H["proj1_b"], False)
out += arr(H["proj2_w"], True) + arr(H["proj2_b"], False) + arr(W.detach().numpy(), True) + arr(bias.detach().numpy(), False)
for i, b in enumerate(bank):
    out += txt(b["name"]) + txt(b["fingerprint"]) + arr(audio[i], True)
open(a.out, "wb").write(bytes(out))
print(f"wrote {a.out}: {len(out) / 1e6:.2f} MB")
