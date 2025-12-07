# Atom Echo Volume Monitor

M5Stack Atom Echoを使用した音量モニタリングシステムです。リアルタイムで音量を測定し、WebSocketを通じてブラウザに表示します。

## 機能

- ✅ M5Stack Atom Echo PDMマイクからの音声入力
- ✅ リアルタイムRMS計算による音量測定
- ✅ WebSocketによるリアルタイムデータ配信
- ✅ レスポンシブなWebインターフェース
- ✅ Wi-Fi接続（設定可能）

## 必要なハードウェア

- M5Stack Atom Echo
- USB-C ケーブル

## 必要なライブラリ

- M5Unified (v0.2.11以降)
- M5GFX
- WebSockets

## セットアップ

1. Arduino IDEまたはarduino-cliをインストール
2. M5Stack ESP32ボードマネージャをインストール
3. 必要なライブラリをインストール
4. `AtomEchoVoiceMonitor.ino`を開く
5. Wi-Fi認証情報を設定:
   ```cpp
   const char* ssid = "あなたのSSID";
   const char* password = "あなたのパスワード";
   ```
6. ボードに書き込み

## 使い方

1. Atom Echoをリセット
2. シリアルモニタでIPアドレスを確認
3. ブラウザで `http://<IPアドレス>` にアクセス
4. リアルタイムで音量が表示されます

## トラブルシューティング

### I2S競合エラー
M5Atomライブラリではなく、M5Unifiedライブラリを使用してください。

### 音量が0のまま
`M5.Mic.record()`のバッファサイズとRMS計算を確認してください。

## ライセンス

MIT License

## 作成者

Created with M5Unified library
