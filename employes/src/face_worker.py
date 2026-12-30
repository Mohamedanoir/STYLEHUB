"""Read base64 JPEG frames from stdin. Return one JSON result per frame."""

import base64
import json
import os
import sys

import cv2
import numpy as np


def send(**message):
    print(json.dumps(message, separators=(",", ":")), flush=True)


def analyze(frame, detector, recognizer, enrollment):
    height, width = frame.shape[:2]
    detector.setInputSize((width, height))
    _, faces = detector.detect(frame)
    if faces is None or len(faces) != 1:
        send(state="multiple" if faces is not None and len(faces) > 1 else "missing")
        return
    face = faces[0]
    x, y, w, h = face[:4]
    eye_distance = abs(float(face[4] - face[6]))
    if min(w, h) < 90 or eye_distance < 25:
        send(state="nearer")
        return
    aligned = recognizer.alignCrop(frame, face)
    feature = recognizer.feature(aligned).reshape(-1)
    length = float(np.linalg.norm(feature))
    if not np.isfinite(length) or length <= 0:
        send(state="missing")
        return
    message = {
        "state": "face",
        "box": [float(x / width), float(y / height), float(w / width), float(h / height)],
        "turn": float((face[8] - (face[4] + face[6]) / 2) / eye_distance),
        "descriptor": base64.b64encode((feature / length).astype("<f4").tobytes()).decode("ascii"),
    }
    if enrollment:
        reference = cv2.cvtColor(cv2.resize(aligned, (80, 80)), cv2.COLOR_BGR2GRAY)
        ok, encoded = cv2.imencode(".jpg", reference, [cv2.IMWRITE_JPEG_QUALITY, 45])
        if ok:
            message["reference"] = base64.b64encode(encoded.tobytes()).decode("ascii")
    send(**message)


def main():
    models, mode = sys.argv[1:3]
    detector = cv2.FaceDetectorYN.create(os.path.join(models, "yunet.onnx"), "", (640, 480))
    recognizer = cv2.FaceRecognizerSF.create(os.path.join(models, "sface.onnx"), "")
    send(state="ready")
    for line in sys.stdin.buffer:
        try:
            data = np.frombuffer(base64.b64decode(line, validate=False), dtype=np.uint8)
            frame = cv2.imdecode(data, cv2.IMREAD_COLOR)
            if frame is None:
                send(state="missing")
                continue
            analyze(frame, detector, recognizer, mode == "enroll")
        except (cv2.error, ValueError):
            send(state="missing")


if __name__ == "__main__":
    main()
