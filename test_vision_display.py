#!/usr/bin/env python3
"""
测试 vision_daemon 标注帧显示
启动一个窗口显示 vision_daemon 返回的带标注的帧
"""

import cv2
import numpy as np
import requests
import time
import sys

def main():
    http_port = 8089
    url = f"http://127.0.0.1:{http_port}/frame.jpg"
    result_url = f"http://127.0.0.1:{http_port}/result"

    print(f"连接到 vision_daemon HTTP 端口: {http_port}")
    print(f"图像 URL: {url}")
    print(f"结果 URL: {result_url}")
    print("按 'q' 退出")

    # 创建窗口
    cv2.namedWindow("Vision Daemon - Annotated Frame", cv2.WINDOW_NORMAL)
    cv2.resizeWindow("Vision Daemon - Annotated Frame", 640, 480)

    frame_count = 0
    start_time = time.time()

    while True:
        try:
            # 获取带标注的帧
            response = requests.get(url, timeout=2)
            if response.status_code == 200:
                # 解码 JPEG
                nparr = np.frombuffer(response.content, np.uint8)
                frame = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

                if frame is not None:
                    frame_count += 1
                    elapsed = time.time() - start_time
                    fps = frame_count / elapsed if elapsed > 0 else 0

                    # 显示 FPS
                    cv2.putText(frame, f"FPS: {fps:.1f}", (10, 30),
                               cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

                    # 显示帧
                    cv2.imshow("Vision Daemon - Annotated Frame", frame)
                    print(f"\r帧 #{frame_count}, FPS: {fps:.1f}, 形状: {frame.shape}", end="", flush=True)
            elif response.status_code == 204:
                print("\r等待帧...", end="", flush=True)
            else:
                print(f"\rHTTP 错误: {response.status_code}", end="", flush=True)

            # 获取识别结果
            try:
                result_response = requests.get(result_url, timeout=1)
                if result_response.status_code == 200:
                    result = result_response.json()
                    if result:
                        goods_name = result.get('goods_name_cn', '未知')
                        confidence = result.get('confidence', 0)
                        hand_detected = result.get('hand_detected', False)

                        if hand_detected:
                            print(f"\r检测到手部! 请移开双手", end="", flush=True)
                        elif goods_name:
                            print(f"\r识别结果: {goods_name} (置信度: {confidence:.2%})", end="", flush=True)
            except:
                pass

        except requests.exceptions.RequestException as e:
            print(f"\r连接错误: {e}", end="", flush=True)
            time.sleep(1)
        except Exception as e:
            print(f"\r错误: {e}", end="", flush=True)

        # 按 'q' 退出
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cv2.destroyAllWindows()
    print("\n测试结束")

if __name__ == "__main__":
    main()
