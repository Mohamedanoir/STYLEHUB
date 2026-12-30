import audioop
import base64
import io
import json
import math
import os
import struct
import sys
import wave

folder, rate, channels, kind = sys.argv[1:]
sys.path.insert(0, os.path.join(folder, "packages"))
from vosk import KaldiRecognizer, Model, SetLogLevel, SpkModel

SetLogLevel(-1)
rate, channels = int(rate), int(channels)
pcm = base64.b64decode(sys.stdin.buffer.read().strip(), validate=True)
if kind == "float":
    pcm = b"".join(struct.pack("<h", max(-32768, min(32767, int(x * 32768))))
                   for (x,) in struct.iter_unpack("<f", pcm))
elif kind == "int32":
    pcm = audioop.lin2lin(pcm, 4, 2)
elif kind == "uint8":
    pcm = audioop.lin2lin(audioop.bias(pcm, 1, -128), 1, 2)
if channels == 2:
    pcm = audioop.tomono(pcm, 2, 0.5, 0.5)
if rate != 16000:
    pcm = audioop.ratecv(pcm, 2, 1, rate, 16000, None)[0]

model = Model(os.path.join(folder, "vosk-model-small-fr-0.22"))
speaker = SpkModel(os.path.join(folder, "vosk-model-spk-0.4"))
recognizer = KaldiRecognizer(model, 16000, speaker)
recognizer.AcceptWaveform(pcm)
result = json.loads(recognizer.FinalResult())
vector = result.get("spk", [])
norm = math.sqrt(sum(x * x for x in vector))
if result.get("spk_frames", 0) < 80 or len(vector) != 128 or not math.isfinite(norm) or norm == 0:
    print("{}")
else:
    audio = io.BytesIO()
    with wave.open(audio, "wb") as output:
        output.setparams((1, 2, 16000, 0, "NONE", "not compressed"))
        output.writeframes(pcm)
    print(json.dumps({
        "text": result.get("text", ""),
        "template": base64.b64encode(struct.pack("<128f", *(x / norm for x in vector))).decode(),
        "wav": base64.b64encode(audio.getvalue()).decode(),
    }))
