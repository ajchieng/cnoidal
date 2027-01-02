"""CLAP's text half as a plain RoBERTa model, for llama.cpp's converter, plus the small head that
follows it (pooler, projection), which ASK applies itself.

usage: python -I export_text_encoder.py <out folder> [--model laion/clap-htsat-unfused] [--check]

Writes <out>/roberta/ (config, weights, tokenizer: what convert_hf_to_gguf.py reads) and
<out>/head.npz. With --check, confirms the plain RoBERTa gives CLAP's own numbers. Then:
  python -I <llama.cpp>/convert_hf_to_gguf.py <out>/roberta --outtype f16 --outfile <out>/clap-text-f16.gguf

CLAP's text vector for a request is, in order: RoBERTa's hidden state at the first token (what
llama-server returns with --pooling cls), the pooler (dense, tanh), the projection (dense, ReLU,
dense), made unit length. ASK then applies the bank-trained adapter (scripts/clap/build_bank.py).
"""
import argparse, os
import numpy as np, torch
from transformers import ClapModel, ClapProcessor, RobertaConfig, RobertaModel

ap = argparse.ArgumentParser()
ap.add_argument("out")
ap.add_argument("--model", default="laion/clap-htsat-unfused")
ap.add_argument("--check", action="store_true")
a = ap.parse_args()
os.makedirs(os.path.join(a.out, "roberta"), exist_ok=True)

clap = ClapModel.from_pretrained(a.model).eval()
proc = ClapProcessor.from_pretrained(a.model)
tc = clap.config.text_config
cfg = RobertaConfig(vocab_size=tc.vocab_size, hidden_size=tc.hidden_size, num_hidden_layers=tc.num_hidden_layers,
                    num_attention_heads=tc.num_attention_heads, intermediate_size=tc.intermediate_size,
                    hidden_act=tc.hidden_act, max_position_embeddings=tc.max_position_embeddings,
                    type_vocab_size=tc.type_vocab_size, layer_norm_eps=tc.layer_norm_eps,
                    pad_token_id=tc.pad_token_id, bos_token_id=tc.bos_token_id, eos_token_id=tc.eos_token_id,
                    hidden_dropout_prob=0.0, attention_probs_dropout_prob=0.0)
rob = RobertaModel(cfg, add_pooling_layer=True).eval()
missing, unexpected = rob.load_state_dict(clap.text_model.state_dict(), strict=False)
buffers = ("position_ids", "token_type_ids")          # index buffers, not weights
real = [k for k in missing + unexpected if not k.endswith(buffers)]
assert not real, real
rob.save_pretrained(os.path.join(a.out, "roberta"))
proc.tokenizer.save_pretrained(os.path.join(a.out, "roberta"))

p = clap.text_projection
head = {"pooler_w": rob.pooler.dense.weight, "pooler_b": rob.pooler.dense.bias,
        "proj1_w": p.linear1.weight, "proj1_b": p.linear1.bias, "proj2_w": p.linear2.weight, "proj2_b": p.linear2.bias}
np.savez(os.path.join(a.out, "head.npz"), **{k: v.detach().numpy().astype(np.float32) for k, v in head.items()})
print("wrote", a.out, "| activation after projection layer 1:", type(p.activation).__name__)

if a.check:
    texts = ["dusty lofi chords with vinyl crackle", "drill bass with long slides", "a"]
    with torch.no_grad():
        inp = proc.tokenizer(texts, return_tensors="pt", padding=True)
        f = clap.get_text_features(**inp)
        want = torch.nn.functional.normalize(getattr(f, "pooler_output", f), dim=-1)
        cls = rob(**inp).last_hidden_state[:, 0]
        pooled = torch.tanh(cls @ head["pooler_w"].T + head["pooler_b"])
        h = p.activation(pooled @ head["proj1_w"].T + head["proj1_b"])
        got = torch.nn.functional.normalize(h @ head["proj2_w"].T + head["proj2_b"], dim=-1)
    print("CLAP vs plain RoBERTa + head, cosine per text:", [round(float(x), 6) for x in (want * got).sum(-1)])
