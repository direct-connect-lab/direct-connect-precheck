# `direct_connect` 導入前チェック用パッケージ

> **位置づけ**: 本パッケージは、導入前に **「研究用としての前提条件」「対応範囲とメンテナンス境界」「ご自身の PC / VPS 環境が適合するか」** を AI と一緒に事前確認するための評価用パッケージです（本体ソースコード・暗号/VM テストベクタ・独自戦略は含まれません）。

> **English Overview**: This repository is the free pre-purchase evaluation kit for **`direct_connect`** (`v1.1.0`) — a clean-room, pure-Rust MT5 terminalless protocol research core (non-commercial research / demo-only / no proprietary trading strategies or core source code included / no vendor support). `v1.1.0` supports latest-build HMAC-SHA256 extended order signing (with legacy fallback), expanded 7-category synthetic test vectors, and verified Android Studio emulator E2E via Android NDK JNI (`arm64-v8a`/`x86_64`; Android app/JNI not bundled). Intended exclusively for software developers and technical researchers; not a consumer (B2C) product and not intended for consumers in the EU/EEA.
> Detailed documentation is maintained in Japanese (Single Source of Truth), but international developers can open this folder in any AI IDE (**Antigravity IDE**, **Claude Code**, **Cursor**, **VSCode + Copilot**, **Codex**, etc.) and ask: *"Explain this repository in English and run `scripts/check_environment.py`"*.
> Full research source package (`direct_connect_research`, one-time purchase, limited-lot release — see sales page for current price and availability): `https://ec.jpyc-service.com/shops/kagen`

---

## 1. まず最初に AI に聞いてみてください

本フォルダを **Antigravity IDE（推奨）** や **Claude Code / Cursor / VSCode + GitHub Copilot / Codex** 等の任意の AI 開発環境で開き、チャットに次のように入力すると、本プロジェクトの全体像・注意点・環境チェック結果を案内してくれます（ブラウザ型 AI を使う場合は `AGENTS.md` と `docs/` 配下資料を添付して利用できます）：

```text
このパッケージについて調べて、研究用の意味・現在の制約・リスクを日本語で教えてください。
```

```text
scripts/check_environment.py を実行して、私の環境が導入条件を満たしているか確認してください。
```

> ※ `scripts/check_environment.py` は Python 3 標準ライブラリのみで動作します。Python 未導入の環境でも、AI に依頼すれば OS 標準コマンド（PowerShell / bash 等）で同等の環境診断と Python 3.10+ / Rust 導入案内を行えます。

その他の質問例は [PROMPT_TEMPLATES.md](PROMPT_TEMPLATES.md) にまとめています。

---

## 2. 「研究用」の意味と重要な注意点

1. **現在の確認済みサーバー仕様・ビルドにのみ対応しています**
   - 詳細は [COMPATIBILITY_MATRIX.md](COMPATIBILITY_MATRIX.md) を参照してください。
   - **`v1.1.0` 更新点**: 最新確認済みサーバービルド向けの標準拡張注文署名（HMAC-SHA256 ベース）主経路＆従来互換フォールバック両対応、合成テストベクタ全 7 カテゴリ拡充、および Android NDK JNI（`arm64-v8a` / `x86_64`）による Android Studio エミュレータ E2E 検証済み（※Android アプリ／JNI ブリッジ自体は非同梱）。
2. **将来の仕様変更時は「解析して追従する」前提です**
   - ログイン手順の変更、新規 TLV タグの追加、暗号層等の変更、あるいはログイン時の算術 VM 命令コード（`Tag **` / `Tag **`）に未知パターンが出現した場合、コアは誤認証や口座ロックを防ぐため **Fail-Closed で即停止** します。
   - その場合は **ローカル環境の公式端末（デモ口座・プロキシ設定 OFF）の通信を管理者権限ターミナルでの OS パッシブキャプチャ（`pktmon` 等を第一推奨。現行の新しい `terminal64` ビルドでは SOCKS5 プロキシ方式でキャプチャできない／停滞するケースが多いため、最初からプロキシ方式は試さない）でゼロフック観測し、同梱の解析手順書（導入後パッケージ収録）に沿って AI と共同で解析・ルール追加を行う運用** が前提となります。
   - 導入後パッケージには、通信観測ツール群に加えて、**① 認証仕様・算術ロジックの定期点検およびオフライン回帰検証を行う日次チェックツール**（非 OTP 口座の一括点検 `--check-vm` ＋ **OTP 認証口座の読取専用接続テスト `--login-only --otp-prompt --redact-balance`** の 2 階建て確認）、および **② 観測トレースから未知パターンの計算式候補をオフライン探索し、設定ルールへの取り込み・検証を支援するツール** が研究継続用として同梱されています（※ サーバー更新への無人完全自動追従ではなく、早期検知と AI 共同解析・ルール反映を効率化する研究支援ツールです）。
   - あわせて、利用者自身の口座構成（非 OTP ＋ OTP 口座・複数ブローカー・OS 別の対話ラッパー等）に合わせた **専用のローカル点検モジュール／スクリプト（`*.local.ps1` / `*.local.sh` / `*.local.py`）も、パスワード・TOTP 秘密鍵をコードへ残さず導入後パッケージの除外設定保護のもとで AI と共同作成・運用できる設計** です。
3. **導入後の初回セットアップは、お使いの AI と対話しながら 1 口座目から進められます**
   - 特定の IDE や特定の LLM に縛られず、Antigravity IDE（推奨）のほか Claude Code / Cursor / Copilot / Codex 等の任意の AI 開発環境で研究を進められます（導入後パッケージでは `AGENTS.md` を原本に `CLAUDE.md` / `GEMINI.md` / `.github/copilot-instructions.md` を同梱。仕様変更解析時は推論能力の高い上位モデルを推奨）。
   - **パスワードをチャット欄へ貼らずに環境変数やローカル専用設定ファイル（Git 除外済み）で安全に扱う方法、2FA/OTP の実行時対話入力、公式 MT5 端末のパス設定が不要である点、1 口座目の接続確認から複数口座への増やし方まで** を AI が対話形式でガイドします。
   - **独自開発環境構築 ＆ 他言語・マルチ環境への移植性**: 導入後パッケージには純 Rust ソース・言語非依存仕様書・テストベクタが一式収録されているため、開発環境を整えられる研究者であれば、Docker / 軽量 Linux VPS / クロスコンパイル等の独自環境を AI と共同構築したり、コーディング得意な AI を用いて **Go / Java / Python / Swift / Kotlin 等の他言語** や **Windows / macOS / Linux / Android / iOS 等の各種実行環境** へ移植し、テストベクタでバイト一致検証しながら実装を進めることも技術的に可能です（純 Rust コアの Windows＋C-ABI 実機確認に加え、Android NDK JNI による Android Studio エミュレータ上でのライブデモ E2E 動作確認まで実施済み・※Android アプリ/JNI 非同梱。macOS / Linux / iOS / Android 実機長期稼働や他言語移植版は動作保証・サポート外、個人・非商用研究範囲限定）。
4. **完成品の自動売買ツールではありません（研究用ストラテジサンプル／執行実証 CLI ＆ リアル口座・改変の境界）**
   - 導入後パッケージに含まれる研究用ストラテジサンプル 3 本（`sample_sma_cross` / `sample_bar_logger` / `sample_batch_lifecycle` — `--run-sample` で全 13 アクション実装・接続済み）およびプロトコル・執行実証 CLI（`--e2e-demo` / `--bench-test-b` / `--bench-test-c`：複数ポジションの非同期 SL/TP 一括移動・一括決済・複数ペア両建てヘッジの非同期相殺決済を即座にテスト＆CSV 計測可能）は、API・プロトコル検証およびデモ口座疎通確認用であり、収益を保証するものではありません。
   - 既定 CLI および研究用ストラテジサンプルは、誤発注を防ぐ標準安全設計として MQL5 `ACCOUNT_TRADE_MODE_DEMO` 相当の **3 重 Demo-Only ガード** によりデモ口座限定で動作します。これは **技術的にリアル口座での運用ができないという意味ではなく**、研究者の自己責任（ブローカー規約・法令確認、十分なデモ検証、キルスイッチ等の安全対策、非商用研究範囲の遵守）および十分な注意のもとでソースコードを改変・拡張すること自体は可能です。
5. **販売元による個別サポートはありません（AI 共同研究・自走前提）**
   - 本パッケージは購入者自身が AI と共同で研究・検証・課題解決を進めることを前提とした売り切り提供であり、**販売元による個別サポート（質問対応・環境構築代行・個別トラブル対応・個別保守）は一切行いません（ノーサポート）。**

---

## 3. 収録ファイル構成

- [LICENSE](LICENSE): 非商用・導入前評価専用ライセンス（そのままの商用利用・無断再配布禁止）
- [GEMINI.md](GEMINI.md) / [AGENTS.md](AGENTS.md) / [CLAUDE.md](CLAUDE.md) / [.github/copilot-instructions.md](.github/copilot-instructions.md): 各種 AI アシスタントが本パッケージを正しく説明・診断するための行動規約（`AGENTS.md` 共通参照）
- [COMPATIBILITY_MATRIX.md](COMPATIBILITY_MATRIX.md): 対応済みサーバー機能と未保証領域の一覧
- [PROMPT_TEMPLATES.md](PROMPT_TEMPLATES.md): 導入前に AI へ投げる質問テンプレート集
- [docs/GOVERNANCE.md](docs/GOVERNANCE.md): クリーンルーム宣言・安全防壁・利用責任境界
- [docs/00_overview_and_architecture.md](docs/00_overview_and_architecture.md): 全体像・3 層アーキテクチャ・サーバー 2 層構造・概要シーケンス図・遅延/環境ガイド
- [docs/01_api_reference_and_usage_guide.md](docs/01_api_reference_and_usage_guide.md): 利用可能メソッド・イベント・プロパティ・計算 API 一覧 ＆ 実務注意事項
- [docs/direct_connect_core.h](docs/direct_connect_core.h): C-ABI 公開インターフェース定義（参照用ヘッダ）
- [scripts/check_environment.py](scripts/check_environment.py): ログイン不要の事前環境チェッカー（Python 3 標準ライブラリのみ。Python 未導入時は AI が OS 標準コマンドで代替診断可能）

---

## 4. 導入後パッケージ（研究用フルソース一式）の入手先

- **公開評価用リポジトリ（本 `precheck` パッケージ・無料）**:
  `https://github.com/direct-connect-lab/direct-connect-precheck`
- **導入後パッケージ（`direct_connect_research`・研究用フルソース一式）の販売先**:
  `https://ec.jpyc-service.com/shops/kagen`
  - 価格・形態: **販売ページ記載の売り切り価格**（サブスクリプションなし）
  - 提供枠: **プロトコル研究基盤としてのエコシステム健全性・品質維持のため、提供枠を少数限定（ロット制）としています**（現在の提供枠・在庫状況は販売ページをご確認ください）
  - 決済・AI ショップ連携: **`JPYC`（対応チェーン: `Polygon` ネットワーク限定）** による **`x402` ガスレス決済** およびストアフロント MCP（`com.jpyc-service/ec-storefront`）に対応
    - ※ 手動（ブラウザ＋ウォレット）で購入される場合は、MCP 経由と異なりネットワーク選択を誤りやすいため、**ウォレットのネットワークと保有 JPYC が `Polygon` チェーン上であること**を必ずご確認ください（最新の対応チェーン・決済条件は販売ページ上の表示もご確認ください）。
- **購入前チェックと免責事項**:
  - 購入前に、必ず本評価パッケージに含まれる [scripts/check_environment.py](scripts/check_environment.py)、[COMPATIBILITY_MATRIX.md](COMPATIBILITY_MATRIX.md)、および [docs/GOVERNANCE.md](docs/GOVERNANCE.md) をご自身の環境・AI アシスタントで確認してください。
  - 本パッケージは**研究用・無保証・ノーサポート（販売元による個別サポートなし）・売り切り**であり、デジタルデータの性質上、購入後の返品・返金には応じられません。また、投資助言や運用収益の保証は一切行いません。本パッケージはソフトウェア開発者・技術研究者向けであり、一般消費者（B2C）および EU/EEA 域内の一般消費者への提供を目的としたものではありません（Not intended for consumers in the EU/EEA）。
