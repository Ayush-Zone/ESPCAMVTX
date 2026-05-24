import socket
import cv2
import numpy as np
from collections import defaultdict
import time

UDP_IP   = "0.0.0.0"
UDP_PORT = 1234

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))

print(f"Listening on UDP port {UDP_PORT}...")

frames = defaultdict(dict)
expected_packets = {}
last_frame_id = -1

# FPS counter
frame_count = 0
last_time = time.time()

while True:
    data, addr = sock.recvfrom(1500)

    if len(data) < 6:
        continue

    frame_id = int.from_bytes(data[0:2], "little")
    packet_id = int.from_bytes(data[2:4], "little")
    total_packets = int.from_bytes(data[4:6], "little")
    payload = data[6:]

    frames[frame_id][packet_id] = payload
    expected_packets[frame_id] = total_packets

    if len(frames[frame_id]) == total_packets:
        jpg_bytes = b"".join(frames[frame_id][i] for i in range(total_packets))
        img = cv2.imdecode(np.frombuffer(jpg_bytes, dtype=np.uint8), cv2.IMREAD_COLOR)

        if img is not None:
            cv2.imshow("ESP32-CAM Stream", img)

            # Count FPS
            frame_count += 1
            now = time.time()
            if now - last_time >= 1.0:
                print(f"FPS: {frame_count}")
                frame_count = 0
                last_time = now

        frames.pop(frame_id, None)
        expected_packets.pop(frame_id, None)

        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

cv2.destroyAllWindows()
