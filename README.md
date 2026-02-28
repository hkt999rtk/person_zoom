# person_zoom

`person_zoom` 是一個以 TensorFlow Lite + OpenCV 為核心的人物偵測與自動取景（zoom/crop）範例程式。  
程式會從攝影機或影片讀入畫面，偵測人物位置後進行平滑追蹤，並輸出裁切後影像序列與偵測結果 JSON。

## 主要功能

- 讀取攝影機（預設）或影片檔
- 使用 `models.ini` 指定的 TFLite 物件偵測模型
- 以人物框為主做平滑縮放與視角移動（`ai_zoom.ini`）
- 輸出偵測資訊到 `detect.json`
- 將追蹤後畫面輸出為 `output/output-xxxx.jpg`

## 環境需求

- CMake 3.12+
- C++20 編譯器（例如 g++/clang++）
- OpenCV（由 CMake `find_package(OpenCV REQUIRED)` 載入）
- Boost（由 CMake `find_package(Boost REQUIRED)` 載入）
- TensorFlow Lite 靜態庫（`libs/` 內相關 `.a` 檔）
- ffmpeg（可選，用於把輸出圖片合成影片）

## 專案結構（重點）

- `main.cpp`：主流程（讀影像、偵測、追蹤、輸出）
- `inference.cpp/.h`：模型載入與推論
- `smooth_zoom.cpp/.h`：平滑 zoom 計算
- `models.ini`：模型與閾值設定
- `ai_zoom.ini`：追蹤平滑參數
- `deploy/<model_name>/model.tflite`：模型檔位置
- `libs/`：TFLite 相關靜態庫

## 建置

```bash
mkdir -p build output
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

如果 `libs/` 內缺少 TensorFlow Lite 相關 `.a` 檔，可參考 `cplibs.sh`（其中路徑為作者本機路徑，通常需要自行調整）。

## 執行

1. 使用攝影機（預設 index 0）：

```bash
./build/person_zoom
```

2. 使用影片檔：

```bash
./build/person_zoom ./your_video.mp4
```

按 `q` 可結束執行。

## 輸出說明

- `detect.json`：每一幀會寫入一筆偵測結果（JSON line）
- `output/output-xxxx.jpg`：追蹤後影像序列
- 視窗顯示：
  - `PRO2 person tracking`：輸出後畫面
  - `detected`：偵測框參考畫面

可用 ffmpeg 合成影片：

```bash
ffmpeg -framerate 30 -i output/output-%04d.jpg -c:v libx264 output.mp4
```

## 模型與參數調整

- 在 `models.ini` 啟用模型節點（目前 `yolov4-416-fp32` 為 `default=1`）
- 模型節點名稱需對應實際檔案路徑：`deploy/<節點名稱>/model.tflite`
- `score` 與 `iou` 可調整偵測過濾閾值
- 在 `ai_zoom.ini` 調整：
  - `avg_w`：平滑程度（越大越平滑）
  - `box_m_512`：追蹤框外擴比例

## 已知注意事項

- 執行前請先建立 `output/` 目錄（否則圖片輸出可能失敗）：

```bash
mkdir -p output
```
