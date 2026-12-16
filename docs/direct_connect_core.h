#ifndef DIRECT_CONNECT_CORE_H
#define DIRECT_CONNECT_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DIRECT_CONNECT_ABI_VERSION 1u

/* Account Trade Mode Constants (MQL5 ACCOUNT_TRADE_MODE equivalent) */
#define DIRECT_CONNECT_ACCOUNT_TRADE_MODE_DEMO 0
#define DIRECT_CONNECT_ACCOUNT_TRADE_MODE_REAL 1
#define DIRECT_CONNECT_ACCOUNT_TRADE_MODE_UNKNOWN (-1)

/* FFI Return / Error Codes */
#define DIRECT_CONNECT_FFI_OK 0

/* -1 .. -99: FFI Boundary Errors */
#define DIRECT_CONNECT_ERR_NULL_POINTER (-1)
#define DIRECT_CONNECT_ERR_INVALID_UTF8 (-2)
#define DIRECT_CONNECT_ERR_ABI_VERSION_MISMATCH (-3)
#define DIRECT_CONNECT_ERR_STRUCT_SIZE_MISMATCH (-4)
#define DIRECT_CONNECT_ERR_BUFFER_TOO_SMALL (-5)
#define DIRECT_CONNECT_ERR_PANIC_CAUGHT (-6)
#define DIRECT_CONNECT_ERR_INVALID_ARGUMENT (-7)
#define DIRECT_CONNECT_ERR_RUNTIME_INIT (-8)

/* -100 .. -199: Protocol Errors */
#define DIRECT_CONNECT_ERR_PROTO_INVALID_LENGTH (-100)
#define DIRECT_CONNECT_ERR_PROTO_INVALID_HEADER (-101)
#define DIRECT_CONNECT_ERR_PROTO_LZO_ERROR (-102)
#define DIRECT_CONNECT_ERR_PROTO_CRYPTO_ERROR (-103)
#define DIRECT_CONNECT_ERR_PROTO_FC_RESP_REJECTED (-104)
#define DIRECT_CONNECT_ERR_PROTO_UNSOLVED_VM_OPCODE (-105)
#define DIRECT_CONNECT_ERR_PROTO_UNSUPPORTED_FORMULA (-106)
#define DIRECT_CONNECT_ERR_PROTO_INVALID_UTF16 (-107)
#define DIRECT_CONNECT_ERR_PROTO_JSON_ERROR (-108)
#define DIRECT_CONNECT_ERR_PROTO_OTP_REJECTED (-109)
#define DIRECT_CONNECT_ERR_PROTO_FB66_REJECTED (-110)

/* -200 .. -299: Client / Session / Transport Errors */
#define DIRECT_CONNECT_ERR_CLIENT_NOT_CONFIGURED (-200)
#define DIRECT_CONNECT_ERR_CLIENT_NOT_CONNECTED (-201)
#define DIRECT_CONNECT_ERR_CLIENT_SYMBOL_NOT_FOUND (-202)
#define DIRECT_CONNECT_ERR_CLIENT_TIMEOUT (-203)
#define DIRECT_CONNECT_ERR_CLIENT_IO (-204)
#define DIRECT_CONNECT_ERR_CLIENT_HANDSHAKE (-205)
#define DIRECT_CONNECT_ERR_CLIENT_UNSOLVED_OPCODES (-206)
#define DIRECT_CONNECT_ERR_CLIENT_DISCONNECTED (-207)
#define DIRECT_CONNECT_ERR_CLIENT_MAX_REDIRECTS (-208)
#define DIRECT_CONNECT_ERR_CLIENT_OTP_REQUIRED (-209)
#define DIRECT_CONNECT_ERR_CLIENT_OTP_REJECTED (-210)

/* -300 .. -399: Calc Engine Errors */
#define DIRECT_CONNECT_ERR_CALC_NON_FINITE_INPUT (-300)
#define DIRECT_CONNECT_ERR_CALC_INVALID_VOLUME (-301)
#define DIRECT_CONNECT_ERR_CALC_INVALID_PRICE (-302)
#define DIRECT_CONNECT_ERR_CALC_INVALID_LEVERAGE (-303)
#define DIRECT_CONNECT_ERR_CALC_INVALID_CONTRACT_SIZE (-304)
#define DIRECT_CONNECT_ERR_CALC_INVALID_TICK_SIZE (-305)
#define DIRECT_CONNECT_ERR_CALC_MISSING_CONVERSION_RATE (-306)
#define DIRECT_CONNECT_ERR_CALC_INVALID_TIMEFRAME (-307)
#define DIRECT_CONNECT_ERR_CALC_INVALID_SESSION_WINDOW (-308)

typedef struct Mt5ClientHandle Mt5ClientHandle;

typedef struct FfiConnectConfig {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *host;
    const char *server_name;
    const char *password;
    const char *learned_opcodes_json;
    uint64_t user;
    uint64_t connect_timeout_ms;
    uint64_t post_login_window_ms;
    uint64_t keepalive_idle_ms;
    uint64_t keepalive_poll_ms;
    uint32_t max_redirects;
    uint16_t port;
    uint16_t client_build;
} FfiConnectConfig;

typedef struct FfiLoginResult {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t elapsed_ms;
    int32_t success;
    uint32_t redirect_count;
    uint16_t final_port;
    uint16_t server_build;
    int32_t acc_method;
    uint32_t symbol_count;
    uint32_t _pad0;
    uint8_t final_host[128];
    uint8_t server_name[128];
    uint8_t fp16[32];
    uint8_t error_message[256];
} FfiLoginResult;

typedef struct FfiQuote {
    uint32_t abi_version;
    uint32_t struct_size;
    double bid;
    double ask;
    double last;
    int64_t time_ms;
    uint64_t volume;
    uint8_t symbol[64];
} FfiQuote;

typedef struct FfiAccountSummary {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t login;
    double balance;
    double equity;
    double margin;
    double free_margin;
    double profit;
    double margin_level;
    int32_t leverage;
    int32_t is_trade_allowed;
    int32_t acc_method;
    uint32_t _pad0;
    uint8_t currency[32];
    uint8_t company_name[128];
    uint8_t group[128];
} FfiAccountSummary;

typedef struct FfiOrderInfo {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t ticket;
    uint64_t position_id;
    uint64_t volume;
    uint64_t magic;
    double open_price;
    double current_price;
    double profit;
    double commission;
    int32_t order_type;
    uint32_t _pad0;
    uint8_t symbol[64];
    uint8_t comment[128];
} FfiOrderInfo;

typedef struct FfiSendOrderRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t volume;
    uint64_t magic;
    double price;
    double sl;
    double tp;
    int32_t order_type;
    int32_t digits;
    int32_t slippage;
    uint32_t _pad0;
    uint8_t symbol[64];
    uint8_t comment[128];
} FfiSendOrderRequest;

typedef struct FfiPendingOrderRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t volume;
    uint64_t magic;
    int64_t expiration_sec;
    double price;
    double sl;
    double tp;
    int32_t order_type;
    int32_t digits;
    int32_t expiration_type;
    uint32_t _pad0;
    uint8_t symbol[64];
    uint8_t comment[128];
} FfiPendingOrderRequest;

typedef struct FfiModifyOrderRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t ticket;
    int64_t expiration_sec;
    double price;
    double sl;
    double tp;
    int32_t order_type;
    int32_t digits;
    int32_t expiration_type;
    uint32_t _pad0;
    uint8_t symbol[64];
} FfiModifyOrderRequest;

typedef struct FfiTradeExecResult {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t order_ticket;
    uint64_t deal_ticket;
    uint32_t request_id;
    uint32_t ret_code;
    int32_t accepted;
    uint32_t _pad0;
    double exec_price;
    uint8_t summary[256];
} FfiTradeExecResult;

typedef struct FfiCalcOrderProfitRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    int32_t calc_mode;
    int32_t side;
    double lots;
    double open_price;
    double close_price;
    double contract_size;
    double point;
    double conv_bid;
    double conv_ask;
} FfiCalcOrderProfitRequest;

typedef struct FfiCalcRequiredMarginRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    int32_t calc_mode;
    int32_t side;
    int32_t leverage;
    uint32_t _pad0;
    double lots;
    double price;
    double contract_size;
    double point;
    double margin_initial;
    double conv_bid;
    double conv_ask;
} FfiCalcRequiredMarginRequest;

/* Metadata, Lifecycle, and Diagnostics */
uint32_t direct_connect_abi_version(void);
char *direct_connect_alloc_version_string(void);
void direct_connect_free_string(char *ptr);
int32_t direct_connect_last_error_message(uint8_t *buf, size_t buf_len, size_t *out_len);
int32_t direct_connect_self_test_panic_boundary(void);

/* Client Session API */
int32_t direct_connect_client_create(const FfiConnectConfig *config, Mt5ClientHandle **out_handle);
int32_t direct_connect_client_destroy(Mt5ClientHandle *handle);
int32_t direct_connect_client_set_otp(Mt5ClientHandle *handle, const char *otp_utf8);
int32_t direct_connect_client_connect(Mt5ClientHandle *handle, FfiLoginResult *out_login);
int32_t direct_connect_client_is_connected(const Mt5ClientHandle *handle, int32_t *out_connected);
int32_t direct_connect_client_get_account_trade_mode(const Mt5ClientHandle *handle, int32_t *out_mode);
int32_t direct_connect_client_is_demo_account(const Mt5ClientHandle *handle, int32_t *out_is_demo);
int32_t direct_connect_client_disconnect(Mt5ClientHandle *handle);
int32_t direct_connect_client_subscribe(Mt5ClientHandle *handle, const char *symbol_utf8);
int32_t direct_connect_client_unsubscribe(Mt5ClientHandle *handle, const char *symbol_utf8);
int32_t direct_connect_client_get_quote(
    const Mt5ClientHandle *handle,
    const char *symbol_utf8,
    FfiQuote *out_quote
);
int32_t direct_connect_client_get_quote_async(
    const Mt5ClientHandle *handle,
    const char *symbol_utf8,
    uint64_t timeout_ms,
    uint64_t not_older_ms,
    FfiQuote *out_quote
);
int32_t direct_connect_client_get_account_summary(
    const Mt5ClientHandle *handle,
    FfiAccountSummary *out_summary
);
int32_t direct_connect_client_get_opened_orders_count(
    const Mt5ClientHandle *handle,
    size_t *out_count
);
int32_t direct_connect_client_get_opened_orders(
    const Mt5ClientHandle *handle,
    FfiOrderInfo *out_orders,
    size_t capacity,
    size_t *out_count
);

/* Trade Execution API */
int32_t direct_connect_client_send_order(
    Mt5ClientHandle *handle,
    const FfiSendOrderRequest *req,
    FfiTradeExecResult *out_res
);
int32_t direct_connect_client_send_pending_order(
    Mt5ClientHandle *handle,
    const FfiPendingOrderRequest *req,
    FfiTradeExecResult *out_res
);
int32_t direct_connect_client_order_modify(
    Mt5ClientHandle *handle,
    const FfiModifyOrderRequest *req,
    FfiTradeExecResult *out_res
);
int32_t direct_connect_client_order_cancel(
    Mt5ClientHandle *handle,
    uint64_t ticket,
    const char *symbol_utf8,
    uint64_t volume,
    int32_t digits,
    int32_t order_type,
    FfiTradeExecResult *out_res
);
int32_t direct_connect_client_order_close(
    Mt5ClientHandle *handle,
    uint64_t ticket,
    const char *symbol_utf8,
    uint64_t volume,
    int32_t digits,
    int32_t open_order_type,
    FfiTradeExecResult *out_res
);
int32_t direct_connect_client_send_close_by(
    Mt5ClientHandle *handle,
    const char *symbol_utf8,
    int32_t digits,
    uint64_t buy_ticket,
    uint64_t sell_ticket,
    FfiTradeExecResult *out_res
);

/* Pure Calc API */
int32_t direct_connect_calc_order_profit(
    const FfiCalcOrderProfitRequest *req,
    double *out_profit
);
int32_t direct_connect_calc_required_margin(
    const FfiCalcRequiredMarginRequest *req,
    double *out_margin
);

#ifdef __cplusplus
}
#endif

#endif /* DIRECT_CONNECT_CORE_H */
