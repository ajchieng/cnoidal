# ASK's sound search (LAION-CLAP)

ASK finds factory sounds by words and, where the sound search is installed, by how they sound
(`Source/Assist/SoundSearch.h`). Two things make it work:

| what | where | when to rebuild |
|---|---|---|
| The sound map: CLAP's text head, an adapter trained on the bank's own names, notes and tags, and every factory sound as CLAP's audio half heard it | `Assets/Assist/clap-bank.bin` (3.6 MB, built into the plug-in) | whenever factory sounds or their notes change; a sound changed since is searched by words alone |
| CLAP's text half as a GGUF file, run by a second llama-server | `clap-htsat-unfused-text-f16.gguf` (250 MB) beside the chat model, in `~/Library/Application Support/Cnoidal/Models/` | only for another checkpoint or llama.cpp version |

The checkpoint is [laion/clap-htsat-unfused](https://huggingface.co/laion/clap-htsat-unfused)
(Apache 2.0). `reports/ask-clap-hybrid` on the branch `claude/ask-clap-hybrid-976bbb` has the
measurements that chose it, the adapter and the blend.

## Setting up (once)

A Python 3.11 environment outside the repository, with `torch`, `transformers`, `soundfile` and
`numpy`, and the checkpoint downloaded into it (`ClapModel.from_pretrained`). For the model file,
llama.cpp's converter at the same build as Homebrew's `llama-server` (b13368): only
`convert_hf_to_gguf.py`, `conversion/` and `gguf-py/` are needed.

## The model file

```bash
python -I scripts/clap/export_text_encoder.py <out> --check           # CLAP's text half as RoBERTa, and head.npz
python -s -E <llama.cpp>/convert_hf_to_gguf.py <out>/roberta --outtype f16 --outfile <out>/clap-text-f16.gguf
cp <out>/clap-text-f16.gguf "$HOME/Library/Application Support/Cnoidal/Models/clap-htsat-unfused-text-f16.gguf"
```

`--check` confirms the RoBERTa copy gives CLAP's own vectors (cosine 1.0). llama-server's vectors,
through the head, agree with Python's to a cosine of 0.9999 or better. (The converter runs
without `-I` because it imports its own `conversion/` folder beside it.)

## The sound map

```bash
CNOIDAL_USER_DIR=<empty folder> CnoidalTool ask-bench clapdump <dump>     # every factory sound played three ways, its fingerprint
python -I scripts/clap/build_bank.py <dump> <out>/head.npz Assets/Assist/clap-bank.bin
```

Then rebuild. `clapdump` plays C3 held 2 s with 3 s of ring, C2 held 1.5 s and a C minor seventh
chord held 1.5 s; the map holds the average of CLAP's three vectors. The adapter is trained with
the settings the report chose on held-out sounds (100 steps, L2 0.01, scale 50).

## Trying it

```bash
CnoidalTool clap-live "dusty lofi chords with vinyl crackle"     # START's own server: started, asked, stopped
CnoidalTool shortlist "drill bass with long slides" --clap-port <port>   # against a llama-server started by hand
CnoidalTool ask-bench retrieval <out> --clap-port <port>
```

A server started by hand: `llama-server -m <file> --embeddings --pooling cls -c 512 -b 512 -ub 512
--host 127.0.0.1 --port <port>`. ASK itself uses only a server that START (or the script) began,
on port 8092 or `CNOIDAL_CLAP_PORT`, with its own key.
