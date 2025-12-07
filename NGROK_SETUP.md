# ngrok セットアップガイド

## 1. ngrokアカウント作成（無料）

https://dashboard.ngrok.com/signup

## 2. authtokenを取得

https://dashboard.ngrok.com/get-started/your-authtoken

ログイン後、ダッシュボードに表示されるauthtokenをコピー

## 3. authtokenを設定

```bash
ngrok config add-authtoken YOUR_AUTH_TOKEN
```

`YOUR_AUTH_TOKEN`を実際のトークンに置き換えてください。

## 4. トンネルを起動

```bash
ngrok http 192.168.151.241:80
```

## 5. 公開URLを確認

起動すると以下のような画面が表示されます：

```
Forwarding  https://xxxx-xxxx.ngrok.io -> http://192.168.151.241:80
```

この `https://xxxx-xxxx.ngrok.io` が外部からアクセスできるURLです。

## 注意事項

- 無料版は8時間でセッション切れ
- URLは起動ごとに変わる
- 停止するには `Ctrl+C`
