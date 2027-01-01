# `direct_connect` API リファレンス ＆ 利用ガイド・注意事項

> **本資料の目的**: 本ドキュメントは、MT5 直接接続基盤（`direct_connect`）が提供する **Rust クレート群・C-ABI 共有ライブラリ（`direct_connect_core`）・C# (.NET 9) ラッパの全公開メソッド／プロパティ／イベント／計算関数／ストラテジ契約** と、**AI 利用研究における重要な注意事項（ピットフォール対策）** を 1 枚に整理した公式リファレンスです。

---

## 1. 全体構成と利用レイヤー（Rust / C-ABI / C#）

| 利用形態 | 対象パッケージ / クレート | 安全性・並列モデル | 用途と特徴 |
| :--- | :--- | :--- | :--- |
| **Pure Rust 直接利用** | `direct-connect-client`, `-calc`, `-strategy`, `-proto` | `#![forbid(unsafe_code)]` / Tokio 非同期 | **全機能利用可能**（1-RTT 非同期バッチ、履歴・過去足ダウンロード、ストリームイベント購読、`StrategySlot` 統合） |
| **C-ABI 共有ライブラリ** | `direct-connect-ffi` (`direct_connect_core.h`) | 全境界 `std::panic::catch_unwind` ＋ ABI v1 サイズ検査 | `.NET` / Python / C / C++ / Go 等向け同期ブリッジ（接続・発注・口座照会・銘柄マスタ・複数購読・履歴取得・1-RTT バッチ・Supervisor・基本計算・Demo 検査を公開） |
| **Python 標準アダプタ** | `direct_connect_adapter.py`（購入後研究パッケージ同梱） | 標準ライブラリ `ctypes` のみ（外部依存ゼロ） | `MetaTrader5` ライクな高水準 API＋M1 リサンプル（`M1`〜`D1`）＋起動時構造体レイアウト検査 |
| **C# (.NET 9) ラッパ** | `DirectConnectCore.cs` (`DirectConnect.Mt5.Native`) | `DirectConnectClient` (`IDisposable`) + `DirectConnectException` | `direct_connect_core` DLL を型安全にラップ（P/Invoke＋自動ライブラリ解決） |

---

## 2. クライアント通信メソッド一覧（`Mt5Client` / C-ABI / C#）

### ① セッション接続・OTP・再接続・ヘルス補助

| 機能カテゴリ | Rust (`Mt5Client` / `direct-connect-client`) | C-ABI (`direct_connect_core.h`) | C# (`DirectConnectClient`) | 説明・挙動 |
| :--- | :--- | :--- | :--- | :--- |
| **生成・設定参照・OTP 投入** | `Mt5Client::new(ConnectConfig)`<br>`config(&self) -> &ConnectConfig`<br>`set_otp(&self, otp: Option<String>)` | `direct_connect_client_create`<br>`direct_connect_client_destroy`<br>`direct_connect_client_set_otp` | `new DirectConnectClient(ConnectOptions)`<br>`Dispose()`<br>*(Native `set_otp` で OTP 供給可)* | `ConnectConfig.otp_code` / `set_otp` はワンショット消費。`NULL`/空文字で消去、`None`/クリアで取消 |
| **標準接続・切断** | `connect(&self) -> Result<LoginResult, ClientError>`<br>`disconnect(&self)` | `direct_connect_client_connect`<br>`direct_connect_client_disconnect` | `Connect()`<br>`Disconnect()` | ハンドシェイク -> 認証(+OTP) -> 算術 VM 確認 -> セッション暗号確立 -> ログイン確定（リダイレクト最大 5 回追従）。切断は冪等 |
| **再接続・最速ノード選定** | `connect_fastest(&self, endpoints)`<br>`connect_with_retry(&self, &ReconnectPolicy)`<br>`connect_with_retry_reconciled(&self, &ReconnectPolicy)` | **非公開**（Rust 専用） | **非公開** | `probe_endpoints_tcp_hello` 等で到達 RTT を計測し最速へ接続、または指数バックオフ再接続＋建玉差異 `ReconcileReport` 返却 |
| **常駐監視スーパーバイザ** | `spawn_supervisor(&self, ReconnectPolicy) -> SessionSupervisor`<br>`SessionSupervisor::{stats(), stop()}` | `direct_connect_client_start_supervisor`<br>`direct_connect_client_stop_supervisor`<br>`direct_connect_client_get_supervisor_stats` | **非公開** | RX 無通信監視・自動再接続ループをバックグラウンド管理（OTP 再接続時は Fail-Closed 停止）。Python アダプタからも制御可 |
| **独立ヘルパー関数** | `probe_endpoints_tcp_hello`, `plan_flush_legs`, `env_metadata_from_host`, `classify_account_trade_mode` | `classify_account_trade_mode` は `_get_account_trade_mode` 経由で利用可 | `GetAccountTradeMode()` / `IsDemoAccount()` 経由で利用可 | 接続前レイテンシ計測・両建て相殺ペア計画・ホスト環境メタデータ生成・Fail-Closed 口座種別分類 |

### ② 相場購読・気配値・過去足／約定履歴

| 機能カテゴリ | Rust (`Mt5Client`) | C-ABI (`direct_connect_core.h`) | C# (`DirectConnectClient`) | 説明・挙動 |
| :--- | :--- | :--- | :--- | :--- |
| **Tick 購読・解除** | `subscribe(symbol)` / `subscribe_many(symbols, ignore_not_exist)`<br>`unsubscribe(symbol)` / `unsubscribe_many(symbols)`<br>`is_subscribed(symbol)` / `subscriptions()` | `direct_connect_client_subscribe`<br>`direct_connect_client_unsubscribe`<br>`direct_connect_client_subscribe_many` | `Subscribe(symbol)`<br>`Unsubscribe(symbol)` | `cmd=****/****` による購読管理。`subscribe_many` は未存在銘柄許容フラグ付きで一括購読可能 |
| **気配値取得・損益再計算** | `get_quote(symbol) -> Option<Mt5Quote>`<br>`get_quote_async(symbol, timeout_ms, not_older_ms)`<br>`update_profits(quote: Option<&Mt5Quote>)` | `direct_connect_client_get_quote`<br>`direct_connect_client_get_quote_async`<br>`direct_connect_client_update_profits` | `GetQuote(symbol)`<br>`GetQuoteAsync(symbol, timeoutMs, notOlderMs)` | `get_quote` は最新キャッシュを即時返却。`get_quote_async` は鮮度条件 `not_older_ms` 付き待機 |
| **M1 過去足履歴 (`cmd=****`)** | `download_quote_history_month`<br>`download_quote_history_today`<br>`download_quote_history_m1_range`<br>`download_quote_history_m1_range_with_today_flag` | `direct_connect_client_fetch_quote_history_m1_range`<br>`direct_connect_client_copy_last_quote_history` | **非公開** | M1 過去バー取得（月単位 / 当日差分）。C-ABI は 2 段階 fetch+copy キャッシュで返却（Python アダプタで `M1`〜`D1` リサンプル可） |
| **注文／約定履歴 (`cmd=****`)** | `download_order_history(from_sec, to_sec, timeout_ms)`<br>`download_pending_order_history(from_sec, to_sec, timeout_ms)` | `direct_connect_client_fetch_deal_history`<br>`direct_connect_client_copy_last_deal_history` | **非公開** | 約定履歴 / 待機注文履歴を取得。C-ABI は約定ディール履歴を 2 段階 fetch+copy キャッシュで公開 |

### ③ 単発注文・計測付き単発・低層非同期送出

| 機能カテゴリ | Rust (`Mt5Client`) | C-ABI (`direct_connect_core.h`) | C# | 説明・挙動 |
| :--- | :--- | :--- | :--- | :--- |
| **標準単発取引** | `send_order(SendOrderRequest)`<br>`send_pending_order(PendingOrderRequest)`<br>`order_modify(ModifyOrderRequest)`<br>`order_cancel(CancelOrderRequest)`<br>`order_close(CloseOrderRequest)`<br>`send_close_by(CloseByRequest)` | `direct_connect_client_send_order`<br>`direct_connect_client_send_pending_order`<br>`direct_connect_client_order_modify`<br>`direct_connect_client_order_cancel`<br>`direct_connect_client_order_close`<br>`direct_connect_client_send_close_by` | *(P/Invoke で利用可・ラッパ標準は接続/照会を主に公開)* | `TradeResult` を返却（`accepted`, `ret_code`, `order_ticket`, `price`, `echo_ms`, `lp_hold_ms`）。`SendOrderRequest` / `CloseOrderRequest` は `fill_policy: Option<u32>`（未指定時は銘柄属性から自動解決＋必要時インメモリ自動リカバリ）に対応 |
| **充填ポリシー解決** | `resolve_order_filling(mask)`<br>`client.resolve_symbol_fill_policy(symbol)`<br>`client.set_symbol_fill_policy_override(symbol, fp)`<br>`client.clear_symbol_fill_policy_override(symbol)` | **非公開**（Rust 専用） | **非公開** | `FOK -> IOC -> RETURN` の自動決定。インメモリ完結（外部ファイル作成なし） |
| **詳細ワイヤ時刻付き単発** | `send_order_timed` / `order_modify_timed` / `order_close_timed` / `send_close_by_timed` | **非公開**（Rust 専用） | **非公開** | `send_utc_us`, `write_done_us`, `echo_us`, `progress_us`, `deal_us` を含む `TradeWireTiming` を返却 |
| **低層 0-wait 投入** | `submit_order_async` / `submit_modify_async` / `submit_close_async` / `submit_close_by_async` / `submit_cancel_async` | **非公開**（Rust 専用） | **非公開** | フレーム送信直後に `AsyncSubmitAck { request_id, send_utc_us, write_done_us }` のみ返す非待機プリミティブ |

### ④ 1-RTT 非同期バッチ発注・変更・一括決済 API（Rust 専用）

複数レグを 1 回のラウンドトリップ（1-RTT パイプライン）で連続送出し、`request_id` 相関で結果を収集して `BatchExecReport`（各レグに `echo_ms`・`lp_hold_ms`・`timed_out` を保持）を返します。

| Rust メソッド (`Mt5Client`) | 入力型・タイムアウト引数 | 用途と特記事項 |
| :--- | :--- | :--- |
| **`send_order_batch_async`** | `reqs: &[SendOrderRequest], timeout_ms: u64` | 複数成行（Buy/Sell 混在可）を 1-RTT 一括発注。順不同の `OrderUpdate` 先着も内部バッファで保全 |
| **`send_pending_batch_async`** | `reqs: &[PendingOrderRequest], timeout_ms: u64` | 複数の指値／逆指値注文を 1-RTT 一括配置 |
| **`modify_batch_async`** | `reqs: &[ModifyOrderRequest], timeout_ms: u64` | 保有複数ポジションの SL/TP 変更や複数待機注文の価格変更を 1-RTT 一括更新 |
| **`cancel_batch_async`** | `reqs: &[CancelOrderRequest], timeout_ms: u64` | 複数待機注文の一括取消 |
| **`close_batch_async`** | `reqs: &[CloseOrderRequest], timeout_ms: u64` | 複数保有ポジションの一括決済 |
| **`close_by_batch_async`** | `reqs: &[CloseByRequest], timeout_ms: u64` | 複数ペアの両建て相殺決済を 1-RTT 一括実行 |
| **`close_all_with_closeby_async`**<br>**`close_all_with_closeby_async_with_deviation`**<br>**`close_all_with_closeby_async_with_options`** | `symbol, magic_filter, total_timeout_ms` (+ `close_deviation_pts`, `fill_policy`) | `symbol_allows_close_by(symbol)` が `true` の場合は `plan_flush_legs` で両建て相殺 (`CloseBy`) を優先＋残余ネットを `close_batch_async` で一括決済。ブローカー側で `CloseBy` 無効の銘柄では自動的に個別 `MarketClose` 1-RTT 決済へ切替 |

> **C-ABI 拡張注記**: `send_order_batch_async` / `close_batch_async` / `close_all_with_closeby_async_with_options` は、ABI v1 後方互換拡張として `direct_connect_client_send_order_batch` / `direct_connect_client_close_order_batch` / `direct_connect_client_close_all_with_closeby` で C-ABI へ公開済みです。`send_pending_batch_async` / `modify_batch_async` / `cancel_batch_async` / `close_by_batch_async` 単体は引き続き `direct-connect-client`（Rust）専用です。

---

## 3. プロパティ（状態参照）＆ イベント一覧

### 3.1 口座・接続・建玉・銘柄状態参照（`Mt5Client` / C-ABI / C#）

| 情報カテゴリ | Rust (`Mt5Client`) | C-ABI / `FfiAccountSummary` / `FfiLoginResult` | C# (`DirectConnectClient`) | 備考 |
| :--- | :--- | :--- | :--- | :--- |
| **接続状態・サーバー情報** | `is_connected()`, `last_disconnect_reason()`, `server_build()`, `server_name()`, `server_info()`, `server_timezone_offset_minutes()`, `server_time_sec()`, `current_endpoint()` | `direct_connect_client_is_connected`, `FfiLoginResult` | `IsConnected`, `Connect()` 戻り値 `LoginInfo` | 接続中エンドポイント・ビルド・タイムゾーン/DST・切断理由 |
| **Demo-Only 属性検査**<br>*(`ACCOUNT_TRADE_MODE_DEMO` 相当)* | **`account_trade_mode() -> Mt5AccountTradeMode`**<br>**`is_demo_account() -> bool`** | **`direct_connect_client_get_account_trade_mode`** (`0=Demo, 1=Real, -1=Unknown`)<br>**`direct_connect_client_is_demo_account`** (`1` / `0`) | **`GetAccountTradeMode()`**<br>**`IsDemoAccount()`** | **3 重 Demo-Only ガードの中核**。`server_name` とサーバー通知の口座属性グループ（`group`）双方で検証（Fail-Closed） |
| **口座サマリー・証拠金** | `account()`, `account_method()`, `account_currency()`, `account_company_name()`, `account_currency_digits()`, `account_profit()`, `account_margin()`, `account_equity()`, `account_free_margin()`, `margin_level()`, `is_trade_allowed()`, `account_summary()` | `direct_connect_client_get_account_summary` -> `FfiAccountSummary` | `GetAccountSummary()` -> `AccountSnapshot` | C-ABI 呼び出し時に最新レートで含み損益を自動再計算 |
| **建玉・待機注文一覧** | `orders()`, `get_opened_orders()`, `get_opened_order(ticket)` | `direct_connect_client_get_opened_orders_count`<br>`direct_connect_client_get_opened_orders` -> `FfiOrderInfo[]` | `GetOpenedOrders()` -> `OrderSnapshot[]` | Ticket 昇順で取得（`get_opened_order` 単一検索は Rust 専用） |
| **銘柄マスタ・セッション** | `symbols()`, `resolve_symbol_digits(symbol)`, `resolve_symbol_fill_policy(symbol)`, `symbol_allows_close_by(symbol)`, `symbol_trade_mode(symbol)`, `symbol_sessions(symbol)`, `is_trade_session_open(symbol, utc_now_sec)`, `is_quote_session_open(symbol, utc_now_sec)`, `next_trade_session_open_server_sec(symbol, utc_now_sec)` | `direct_connect_client_get_symbols_count`<br>`direct_connect_client_get_symbols`<br>`direct_connect_client_get_symbol_info` | `LoginInfo.SymbolCount` | 銘柄仕様（`digits`, `point`, `contract_size`, `filling_mode`, `order_mode`, `trade_mode`, `sessions` 等）。セッション判定・次回開場照会は Rust 専用 |
| **回線・RX 診断カウンタ** | `keepalive_pings_sent()`, `server_pings_replied()`, `tick_frames_received()`, `last_tick_time_ms()`, `last_rx_age_ms()` | **非公開**（Rust 専用） | **非公開** | Keepalive 疎通・Tick 無通信監視用メトリクス |

### 3.2 非同期イベント（`client.subscribe_events()` → `tokio::sync::broadcast::Receiver<ClientEvent>`）

| `ClientEvent` バリアント | ペイロード | 発火タイミング・用途 |
| :--- | :--- | :--- |
| `ConnectProgress` | `{ progress: ConnectProgress, error: Option<String> }` | `SendLogin -> SendAccountPassword -> AcceptAuthorized -> RequestTradeInfo -> Connected / Exception / Disconnect` |
| `Quote` | `Mt5Quote` (`symbol, bid, ask, last, time_ms, volume`) | `cmd=****/****` 受信後、`bid > 0 && ask > 0` が揃った最新気配値 |
| `OrderEcho` | `{ request_id: u32, status: u32 }` | 注文受付エコー (`cmd=****`) 受信時 |
| `OrderUpdate` | `OrderUpdateEvent` (`MarketOpen / MarketClose / MarketCloseBy / Order(Placed/Cancelled/Rejected/Expired)`) | リアルタイム約定・注文更新 (`cmd=****`) |
| `OrderProgress` | `Mt5Cmd37ProgressRecord` | リクエスト進捗通知 (`cmd=****`：中間受付 / 完了コード) |
| `OrderHistory` | `Mt5OrderHistoryResponse` | 約定・待機注文履歴ダウンロード完了時 (`cmd=****`) |
| `QuoteHistory` | `Mt5QuoteHistoryResponse` | M1 過去バー取得完了時 (`cmd=****`) |
| `Reconciled` | `ReconcileReport` (`added/removed/unchanged_tickets, resubscribed_symbols, attempts`) | `connect_with_retry_reconciled` または `SessionSupervisor` の自動再接続復帰時 |
| `Disconnect` | `{ reason: Option<String> }` | セッション終了時に 1 回のみ発火 |

> **C-ABI / C# イベント境界**: C-ABI はコールバック関数ポインタを持たず、スレッド安全なポーリング取得モデル（`get_quote` / `get_quote_async` / `get_opened_orders` / `get_account_summary`）で設計されています。

---

## 4. 純粋財務計算・足集計 API（`direct-connect-calc`）

すべて **Zero-I/O・決定論・`#![forbid(unsafe_code)]`** の純粋関数です。不正値（`NaN`, `Inf`, 0 以下のロット/価格、換算レート欠落）は `CalcError` を返します。

| 分類 | Rust API (`direct-connect-calc`) | C-ABI / C# 対応 | 主な仕様・機能 |
| :--- | :--- | :--- | :--- |
| **損益・証拠金** | `calculate_order_profit`<br>`required_margin` | `direct_connect_calc_order_profit` (`CalcOrderProfit`)<br>`direct_connect_calc_required_margin` (`CalcRequiredMargin`) | 全 `CalcMode` (`Forex`, `ForexNoLeverage`, `Cfd`, `CfdLeverage`, `CfdIndex`, `Futures`, `ExchangeStocks`) 対応 |
| **スワップ・口座指標** | `calculate_swap`<br>`calculate_account_metrics` | **非公開**（Rust 専用） | `SwapMode` 0..6（`Disabled` / `Points` / `BaseCurrency` / `Interest*` / `MarginCurrency` / `DepositCurrency`）と有効証拠金・余剰・維持率算出 |
| **銘柄補助・換算** | `get_contract_size`, `get_tick_size`, `get_pip_size`<br>`get_tick_value`, `get_bid_tick_value`, `get_ask_tick_value`, `get_pip_value`<br>`ConversionRates` | **非公開**（Rust 専用） | 直結ペア → 逆ペア (`1/ask`, `1/bid`) → `"USD"` 経由 2 段三角換算を自動解決 |
| **取引時間・セッション** | `day_and_minute_utc`, `is_in_sessions`, `is_quote_session`, `is_trade_session`, `next_session_open` | **非公開**（Rust 専用） | UTC 週内半開区間 `[open_minute, close_minute)` で判定 |
| **OHLCV 足集計** | `bucket_open_time_sec`, `aggregate_ticks_to_bars`, `convert_to_timeframe`, `StreamingBarBuilder` | **非公開**（Rust 専用） | `M1, M5, M15, M30, H1, H4, D1, W1`（月曜 00:00 UTC 基準）、`Mn1`（暦月 1 日）、`CustomSeconds(n)` 対応 |

---

## 5. ストラテジ層インターフェース（`direct-connect-strategy`）

研究パッケージには **研究用ストラテジサンプル 3 本**（`SampleSmaCrossSlot`, `SampleBarLoggerSlot`, `SampleBatchLifecycleSlot`）と汎用マルチスロット基盤が収録されています（商用アルファ戦略は非同梱）。特に `SampleBatchLifecycleSlot` は、第 3 層 `StrategySlot` から **複数ペア両建て `PlaceMarketOrderBatch` ➔ `ModifyPositionsSlTpBatch`（SL/TP 一括移動）➔ `CloseAllPositionsWithCloseBy`（`CloseBy` 一括相殺）➔ `on_exec_feedback` 受信** を行う実装例として機能し、`direct-connect-cli --run-sample` は下表の全 13 アクションに完全対応（実装・接続済み）しています。

- **中核トレイト・ディスパッチャ**: `StrategySlot`, `MultiSlotDispatcher`, `TickInput`, `SymbolBrokerSpec`, `lots_to_mt5_raw`, `normalize_order_volume`, `validate_broker_spec`, `classify_cancel_outcome`, `sort_slot_actions_by_priority`（`Exit` > `Cancel` > `Entry/Modify`）
- **単発 vs 明示バッチアクション (`SlotOrderAction` — `--run-sample` 全 13 種実装・接続済み)**:

| 区分 | アクション名 (`SlotOrderAction`) | 優先度 | 役割・挙動 |
| :--- | :--- | :---: | :--- |
| **単発 (9 種)** | `PlaceMarketOrder` | `Entry/Modify` | 単一の成行注文（Buy / Sell、SL/TP 指定可）を送信 |
| **単発 (9 種)** | `PlaceLimitOrder` | `Entry/Modify` | 単一の指値注文（Buy Limit / Sell Limit、SL/TP 指定可）を配置 |
| **単発 (9 種)** | `ModifyPositionSlTp` | `Entry/Modify` | 指定チケットの保有ポジションの SL/TP を変更 |
| **単発 (9 種)** | `ModifyLimitOrder` | `Entry/Modify` | 指定チケットの待機指値注文の価格・SL/TP を変更 |
| **単発 (9 種)** | `CancelPendingOrder` | `Cancel` | 指定チケットの待機注文 1 件を取消 |
| **単発 (9 種)** | `CancelAllPendingOrders` | `Cancel` | 対象銘柄の待機注文をすべて取消 |
| **単発 (9 種)** | `CloseSinglePosition` | `Exit` | 指定チケットの保有ポジション 1 件を成行決済 |
| **単発 (9 種)** | `CloseByPair` | `Exit` | 指定した Buy / Sell チケット 1 ペアを両建て相殺（`CloseBy`）決済 |
| **単発 (9 種)** | `CloseAllPositionsWithCloseBy` | `Exit` | 対象銘柄の全建玉を両建て相殺優先（`CloseBy` 非対応銘柄は個別成行決済へ自動切替）＋残余一括決済 |
| **明示バッチ (4 種・1-RTT)** | `PlaceMarketOrderBatch` | `Entry/Modify` | 複数レグの成行バスケット注文（Buy/Sell 混在可）を 1-RTT 一括発注（`exec_mode` / `failure_policy` 指定可） |
| **明示バッチ (4 種・1-RTT)** | `PlaceLimitOrderBatch` | `Entry/Modify` | 複数レグの指値バスケット注文を 1-RTT 一括配置（`exec_mode` / `failure_policy` 指定可） |
| **明示バッチ (4 種・1-RTT)** | `ModifyPositionsSlTpBatch` | `Entry/Modify` | 複数保有ポジションの SL/TP を 1-RTT 一括変更（`exec_mode` 指定可） |
| **明示バッチ (4 種・1-RTT)** | `ModifyLimitOrdersBatch` | `Entry/Modify` | 複数待機指値注文の価格・SL/TP を 1-RTT 一括変更（`exec_mode` 指定可） |

- **実行ポリシー**: `BatchExecutionMode`（`AsyncPipeline` / `SequentialSync`）× `BasketFailurePolicy`（`BestEffort` / `RollbackOnPartialFill`）
- **フィードバック (`on_exec_feedback`)**: `SlotExecFeedback::{MarketOrderBatchResult, LimitOrderBatchResult, ModifyPositionsSlTpBatchResult, ModifyLimitOrdersBatchResult}` が `BatchLegOutcome`（`BatchLegExecStatus`: `Filled`, `Placed`, `Modified`, `Rejected`, `PreCheckBlocked`, `SkippedAfterPriorFailure`, `TimedOutAmbiguous`）および `RollbackReport` を返却

### 5.1 導入後 CLI 実行モード一覧（`direct-connect-cli`）

| 系統 | コマンド / フラグ | 用途 | Demo-Only 保護 |
| :--- | :--- | :--- | :---: |
| **オフライン検証** | `--verify-vectors <DIR>` | ゴールデンテストベクタ全 7 カテゴリ（拡張注文署名検証含む）100% バイト一致検証 | 接続なし |
| **読取専用点検** | `--check-vm` / `--login-only` / `--fetch-bars` | VM 命令カバレッジ点検・ログイン疎通・過去バー取得 | 発注なし |
| **単発・ヘッジ E2E** | `--e2e-demo --allow-demo-trade` | 指値変更/取消＋成行/SL・TP移動/決済＋両建て 1 ペア `CloseBy`（または非対応銘柄時は個別決済）＋履歴照会（既定 `EURUSD`、`--symbol`/`--fill-policy` 指定可） | **3 重ガード** |
| **往復 TCA 計測** | `--bench-test-b --allow-demo-trade` | 成行発注 ➔ SL/TP 移動 ➔ 決済サイクルのミリ秒 TCA・スリッページ計測（自動クリーンアップ、既定 `EURUSD`、`--symbol`/`--fill-policy` 指定可） | **3 重ガード** |
| **非同期バースト実証** | `--bench-test-c --allow-demo-trade` | 複数ポジションの非同期 SL/TP 一括移動 (`MODIFY_BURST`)・一括決済 (`CLOSE_BURST`)・複数ペア両建てヘッジ非同期相殺 (`CLOSEBY_BURST`) を即時実行＆CSV 計測（既定 `EURUSD`、`--symbol`/`--fill-policy` 指定可） | **3 重ガード** |
| **第 3 層ストラテジ実行** | `--run-sample --config <JSON>` | `sample_sma_cross` / `sample_bar_logger` / `sample_batch_lifecycle` の Shadow・Demo 常駐稼働（`--fill-policy`・設定 JSON・環境変数対応） | **3 重ガード** |

---

## 6. C-ABI 境界メタデータ ＆ エラーコード体系（`direct_connect_core.h`）

### 6.1 メタデータ・診断 C-ABI 関数
- `direct_connect_abi_version() -> uint32_t`（現在値 `1` = `DIRECT_CONNECT_ABI_VERSION`）
- `direct_connect_alloc_version_string() -> char*`（使用後は必ず `direct_connect_free_string(ptr)` で解放）
- `direct_connect_free_string(char *ptr)`
- `direct_connect_last_error_message(uint8_t *buf, size_t buf_len, size_t *out_len) -> int32_t`（直前呼び出しスレッドのエラー詳細を取得）
- `direct_connect_self_test_panic_boundary() -> int32_t`（`catch_unwind` の動作確認用、正常時は `-6` `DIRECT_CONNECT_ERR_PANIC_CAUGHT` を返却）

### 6.2 数値エラーコード一覧
| 戻り値帯域 | 分類 | 主な定数例 |
| :---: | :--- | :--- |
| `0` | 正常完了 | `DIRECT_CONNECT_FFI_OK` |
| `-1 .. -99` | FFI 境界エラー | `-1` NullPointer, `-2` InvalidUtf8, `-3` AbiVersionMismatch, `-4` StructSizeMismatch, `-5` BufferTooSmall, `-6` PanicCaught, `-7` InvalidArgument, `-8` RuntimeInit |
| `-100 .. -199` | プロトコルエラー (`ProtoError`) | `-104` FcRespRejected, `-105` UnsolvedVmOpcode, `-106` UnsupportedFormula, **`-109` OtpRejected** |
| `-200 .. -299` | クライアント／ネット (`ClientError`) | `-201` NotConnected, `-202` SymbolNotFound, `-203` Timeout, `-206` UnsolvedOpcodes, `-208` MaxRedirects, **`-209` OtpRequired**, **`-210` OtpRejected** |
| `-300 .. -399` | 計算エンジン (`CalcError`) | `-300` NonFiniteInput, `-301` InvalidVolume, `-303` InvalidLeverage, `-306` MissingConversionRate |

---

## 7. 利用時の重要注意事項（実務ピットフォール 12 箇条）

1. **ロット数の内部表現（`1.00 Lot = 100_000_000`）**
   - `SendOrderRequest.volume` などのワイヤー数量は `0.01 Lot = 1_000_000` スケールです。生 `f64` ロットを渡すと発注数量異常・リジェクトになるため、必ず `lots_to_mt5_raw` / `normalize_order_volume` で変換・ステップ丸めしてください。
2. **3 重 Demo-Only ガード（`ACCOUNT_TRADE_MODE_DEMO` 相当）の遵守**
   - `is_demo_account()` は未接続時やサーバー名 / 口座属性グループ（`group`）のいずれかに `"real"`・`"live"` を含む場合、または `"demo"` が確認できない場合に **`false`（Fail-Closed）** を返します。サンプル実行やテスト時はこの防壁を迂回しないでください。
3. **OTP（2FA）のワンショット消費と 0 リトライ停止**
   - `ConnectConfig.otp_code` は初回ログイン試行時に `take()` で破棄されます。OTP 不一致（`****`）・未提示（`****`）および OTP 口座の再接続時未供給は、口座ロック防止のため **リトライ 0 回** で失敗します。自動再接続や再試行前に必ず `set_otp(Some(new_6digits))` で新しいコードを供給してください。
4. **再接続後の状態同期（マージ禁止・Snapshot Reconcile 原則）**
   - 再接続時、クライアントは切断前の古い `orders()` を引き継がず、新規ログイン応答（`cmd=****`）で全置換します。戦略・ホスト側も再接続復帰直後は `orders()` / `account_summary()` で内部状態を必ず再整合（`reconcile`）してください。
5. **部分更新 Tick キャッシュと鮮度判定**
   - 配信される Tick（`cmd=****/****`）は変更項目だけを送る場合があります（クライアントキャッシュが前回正値を補完）。`get_quote` は即時キャッシュ読み取りであるため、発注前など最新相場が必要な場合は `get_quote_async(symbol, timeout_ms, not_older_ms)` を使い、異常スパイク遮断フィルタと併用してください。
6. **1-RTT 非同期バッチ発注の 3 層責務とエッジケース**
   - 第 1 層（`Mt5Client::*_batch_async`）は純粋な 1-RTT 送受信プリミティブであり、**自動リトライも自動ロールバックも行いません**。
   - バスケットの一貫性制御（`RollbackOnPartialFill`）、タイムアウト曖昧レグの前後スナップショット照合（`TimedOutAmbiguous`）、指値キャンセルと約定の競合回収（Fill-vs-Cancel 検知後の成行クローズ）は第 2 層（ランナー）が担当し、自動回収しきれなかった残余や曖昧状態は第 3 層（戦略 `on_exec_feedback`）が最終判断します。
   - `ReduceOnly` / `FlattenNow` キルスイッチ作動中は、既存ポジションの保護変更（`ModifyPositionsSlTpBatch`）・決済・取消のみ許可され、新規／指値拡大バッチはブロックされます。
7. **決済系 `deviation` 分離 ＆ 実残数量クランプ**
   - 新規エントリー（既定 `DEFAULT_TRADE_DEVIATION = 30pt`）と異なり、決済・ロールバック時はスリッページ拒否による逃げ遅れを防ぐため大きめの `close_deviation_pts`（既定 `DEFAULT_CLOSE_DEVIATION = 300pt`, `0` 禁止）を使い、実行直前に `client.orders()` 上の実残数量へクランプすることを推奨します。
8. **C-ABI の `abi_version`・`struct_size`・メモリ寿命**
   - すべての C-ABI 入力／出力構造体へ `abi_version = 1` と `struct_size = sizeof(...)` を設定してください（不一致時は `-3` または `-4` で拒否）。`direct_connect_alloc_version_string()` で得た文字列は必ず `direct_connect_free_string()` で解放してください。
9. **財務計算エンジンの厳格エラー規約（`0.0` 誤返却の禁止）**
   - `direct-connect-calc` は `NaN` / `Inf` / `<= 0` ロット・価格・必要為替レートの欠落時に暗黙 `0.0` を返さず `Err(CalcError)`（FFI では `-300..-399`）を返します。損益通貨換算では利益 `>= 0` に `Bid`、損失 `< 0` に `Ask` が自動選択されます。
10. **意図的に未実装／対象外とされている領域**
    - 板情報（OrderBook / DOM）、歩み値（Times & Sales）、実 Tick 履歴取得、MarketWatch 専用 API、PFX 証明書ログイン、サーバー定義ファイル解析、パスワード変更、デモ口座新規開設、メール本文取得、TOTP 秘密鍵の内蔵自動生成は未実装・対象外です。
11. **休場時間帯・既定 `EURUSD`・充填ポリシー (`fill_policy`) の扱い**
    - `--e2e-demo` / `--bench-test-b` / `--bench-test-c` の既定シンボルは `EURUSD`（最小ロット `0.01`）であり、土日やメンテナンス休場時間帯の発注は市場休場エラーで拒否されます。休場中に売買疎通を試す場合は、`--symbol` で 24/7 取引可能なデモ銘柄（例: `BTCUSD` 等）を指定してください。
    - 成行系リクエストの `fill_policy` は既定 `None`（自動解決）であり、セッション内学習キャッシュ → 銘柄マスタ `filling_mode`（`FOK -> IOC -> RETURN`）→ 既定 `IOC` の順で自動決定され、未指定単発成行が充填ポリシー不一致で拒否された場合のみ他ポリシーへ自動リカバリ＆インメモリ学習します（外部ファイルへの自動書き込みは行いません）。
12. **銘柄ごとの `CloseBy` 可否自動判定（`symbol_allows_close_by`）**
    - Hedging 口座であっても、ブローカーや銘柄の設定（`order_mode`）により `CloseBy` 相殺決済が銘柄単位で無効化されている場合があります。`client.symbol_allows_close_by(symbol)` で事前判定でき、`close_all_with_closeby_async*` および `--e2e-demo` は非対応銘柄を検知すると自動的に個別 `MarketClose` 決済へ切り替えます。

---

> **関連ドキュメント**
> - 全体像・3 層アーキテクチャ・概要シーケンス図: [00_overview_and_architecture.md](00_overview_and_architecture.md)
> - 互換性マトリクス・未保証範囲: [COMPATIBILITY_MATRIX.md](../COMPATIBILITY_MATRIX.md)
> - クリーンルーム規律と免責事項: [GOVERNANCE.md](GOVERNANCE.md)
> - C-ABI ヘッダ定義: [direct_connect_core.h](direct_connect_core.h)
