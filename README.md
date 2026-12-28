# PaySig Swift server with Foundation, C bridge, libcurl and OpenSSL

Publisher: **PaySig Technologies Ltd**


## Production flow

1. Calculate the USD total on your trusted backend. Save a unique order reference, customer ownership and stable idempotency key in your database.
2. Create checkout once; retry the identical body with the SAME idempotency key after an uncertain response. The SDK creates a fresh timestamp, nonce and signature per attempt.
3. Persist the returned checkout ID/URL before redirecting your customer. Never treat a browser return URL as proof of payment.
4. Receive and verify signed webhooks on your backend, or securely poll the checkout API. Match the saved checkout ID, order reference and order_amount_usd. Fulfil only `paid`; review `paid_late`; do not fulfil `pending`, `partially_paid`, `expired` or `awaiting_selection`.
5. In one database transaction, accept each event ID once and create one fulfilment intent per order (unique constraints). Never trust amounts sent by the browser. See https://docs.paysig.io/sdks#complete-examples for durable fulfilment and webhook verification implementations.

## Authentication

The secret remains in a private backend environment or secret manager. Never embed it in browser JavaScript, Flutter, Android or iOS. Enable normal certificate verification; synchronize the server clock. Requests use UTF-8, SHA-256 and HMAC-SHA256:

```text
timestamp + "\n" + nonce + "\n" + METHOD + "\n" + exact_path + "\n" + sha256(raw_body) + "\n" + idempotency_key
```

The body must be the exact bytes sent. GET uses an empty body and empty idempotency key. POST uses a stable printable ASCII key (1–100 characters). Nonces are fresh 16-byte random hex values. These clients refuse redirects and bound requests/responses. They accept all 2xx responses, including checkout creation's HTTP 201.

Generic request supports POST `/api/v2/checkouts`, GET `/api/v2/checkouts/:id`, GET `/api/v2/invoices`, GET `/api/v2/invoices/:id` and POST `/api/v2/invoices`. The advanced invoice endpoint uses asset IDs and token amounts, not USD. Do not issue asset invoices just to check connectivity.

Source beta: **0.1.0-beta.1**. Publisher: **PaySig Technologies Ltd**. MIT license. Registry status and exact installation instructions are recorded at https://docs.paysig.io/sdks#signed-language-clients. Do not assume a package is published until its registry link is shown there. Test with your own non-production project before use. No credentials are included.

## Run the example

Provide `PAYSIG_API_KEY` and `PAYSIG_API_SECRET` privately in the backend environment. Replace ORDER-1001 with a database-backed order reference and persist the retry key; never reuse it for another order.

```sh
See BUILD.md for Linux compilation. Apple-native validation is pending.
```

```swift
import Foundation
let env=ProcessInfo.processInfo.environment
let client=PaySigServer(key:env["PAYSIG_API_KEY"]!,secret:env["PAYSIG_API_SECRET"]!)
let checkout=try client.createCheckout(amountUsd:"25.00",orderReference:"ORDER-1001",idempotencyKey:"checkout-ORDER-1001")
// Persist id and checkout_url before opening checkout.
print(try client.getCheckout(checkout["id"] as! String))
```

Source repository: https://github.com/paysig/paysig-swift-server
