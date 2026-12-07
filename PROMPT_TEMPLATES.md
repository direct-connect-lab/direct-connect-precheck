# 導入前チェック用プロンプト集 (`direct_connect_precheck`)

以下をそのままコピーして AI（Antigravity IDE / Claude Code / Cursor / Copilot / Codex 等）に質問すると、導入判断に必要な確認ができます。

---

## 1. プロジェクトの性質とリスクを把握する
```text
このパッケージについて調べて、以下4点を分かりやすくまとめてください。
1) これは何ができる基盤で、何が「研究用」という意味なのか
2) 現在のサーバー仕様にしか対応していないとはどういう意味か
3) 将来ログイン手順や算術命令コードが変わった場合、具体的にどう対応するのか
4) 導入前に確認しておくべき注意点と免責事項
```

## 2. ご自身の PC / VPS 環境を診断する
```text
scripts/check_environment.py を実行して、私の環境でビルド・検証を行うために不足しているツールがあればインストール手順を教えてください。
```

## 3. 接続先サーバーへのネットワーク疎通（TCP:443）だけ事前確認する
```text
scripts/check_environment.py --probe-host <確認したい接続先ホスト> --probe-port 443 を実行して、この環境から TCP 到達性があるかチェックしてください（ログインは行いません）。
```

## 4. 利用可能メソッド・注意事項・C-ABI 連携・全体シーケンスを確認する
```text
docs/00_overview_and_architecture.md、docs/01_api_reference_and_usage_guide.md、docs/direct_connect_core.h、COMPATIBILITY_MATRIX.md を確認し、
利用可能なメソッド・イベント・プロパティ一覧、利用時の注意事項、および C-ABI 連携と接続シーケンスの全体像を整理してください。
```

## 5. 導入後の初回セットアップ・定期点検（OTP 含む）・専用チェックモジュール作成の流れを確認する
```text
導入後パッケージを Antigravity IDE や Claude Code / Cursor 等の AI 環境で開いたあと、自分のデモ口座（1 口座目）の接続確認から複数口座への拡張、
および MT5 端末・サーバー更新時や日次の予防点検（非 OTP 口座の --check-vm と OTP 口座の読取専用 --login-only --otp-prompt --redact-balance）までは、
パスワード・OTP・公式 MT5 端末の場所などをどのように扱って進める設計になっていますか？
また、自分の口座構成に合わせた専用のローカル点検モジュール／ラッパーを AI と共同作成する際の安全ルールも教えてください。
```
