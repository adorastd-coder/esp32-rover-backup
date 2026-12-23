import cv2
import time
import threading
import numpy as np

from flask import Flask, Response

# =====================================
# BLOCK 1: CAMERA CONFIGURATION
# =====================================

CAMERA_URL = "http://192.168.4.2:8080/video"

# Use 0 instead to test your laptop webcam.
# CAMERA_URL = 0

app = Flask(__name__)

latest_frame = None
lock = threading.Lock()

# =====================================
# BLOCK 2: OBJECT DETECTION MODEL
# =====================================

hog = cv2.HOGDescriptor()

hog.setSVMDetector(
    cv2.HOGDescriptor_getDefaultPeopleDetector()
)

# =====================================
# BLOCK 3: PROCESS CAMERA FOOTAGE
# =====================================

def process_camera():

    global latest_frame

    while True:

        camera = cv2.VideoCapture(CAMERA_URL)

        if not camera.isOpened():

            print("Camera unavailable. Retrying...")

            placeholder = np.zeros(
                (480, 640, 3), dtype=np.uint8
            )

            cv2.putText(
                placeholder,
                "Waiting for camera...",
                (80, 240),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (255, 255, 255),
                2
            )

            success, buffer = cv2.imencode(
                ".jpg", placeholder
            )

            if success:
                with lock:
                    latest_frame = buffer.tobytes()

            camera.release()
            time.sleep(2)
            continue

        print("Mobile camera connected")

        while True:

            success, frame = camera.read()

            if not success:
                print("Camera connection lost")
                break

            frame = cv2.resize(frame, (640, 480))

            # Detect people in the frame

            boxes, weights = hog.detectMultiScale(
                frame,
                winStride=(8, 8),
                padding=(8, 8),
                scale=1.08
            )

            # Draw bounding boxes

            for x, y, w, h in boxes:

                cv2.rectangle(
                    frame,
                    (x, y),
                    (x + w, y + h),
                    (0, 255, 100),
                    2
                )

                cv2.putText(
                    frame,
                    "Person",
                    (x, max(20, y - 10)),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.5,
                    (0, 255, 100),
                    2
                )

            # Display detection count

            cv2.rectangle(
                frame,
                (0, 0),
                (640, 40),
                (20, 30, 40),
                -1
            )

            cv2.putText(
                frame,
                f"OpenCV | People detected: {len(boxes)}",
                (10, 27),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.65,
                (0, 255, 100),
                2
            )

            # Convert processed frame to JPEG

            success, buffer = cv2.imencode(
                ".jpg",
                frame,
                [cv2.IMWRITE_JPEG_QUALITY, 75]
            )

            if success:

                with lock:
                    latest_frame = buffer.tobytes()

        camera.release()
        time.sleep(1)

# =====================================
# BLOCK 4: GENERATE VIDEO STREAM
# =====================================

def generate_frames():

    previous_frame = None

    while True:

        with lock:
            frame = latest_frame

        if frame is None or frame is previous_frame:

            time.sleep(0.03)
            continue

        previous_frame = frame

        yield (
            b'--frame\r\n'
            b'Content-Type: image/jpeg\r\n\r\n'
            + frame +
            b'\r\n'
        )

# =====================================
# BLOCK 5: FLASK WEB SERVER
# =====================================

@app.route("/")
def home():

    return """
    <html>
    <head>
        <title>Rover Computer Vision</title>
    </head>

    <body style="background:#0b1018;
                 color:white;
                 text-align:center;
                 font-family:Arial;">

        <h1>Rover Computer Vision</h1>

        <img src="/video"
             style="width:90%; max-width:800px;">

    </body>
    </html>
    """

@app.route("/video")
def video():

    return Response(
        generate_frames(),
        mimetype=(
            "multipart/x-mixed-replace; boundary=frame"
        )
    )

# =====================================
# BLOCK 6: START SYSTEM
# =====================================

if __name__ == "__main__":

    camera_thread = threading.Thread(
        target=process_camera,
        daemon=True
    )

    camera_thread.start()

    print("Computer vision server started")
    print("Open http://localhost:5000")

    app.run(
        host="127.0.0.1",
        port=5000,
        threaded=True,
        debug=False
    )
