import Foundation
let env=ProcessInfo.processInfo.environment
let client=PaySigServer(key:env["PAYSIG_API_KEY"]!,secret:env["PAYSIG_API_SECRET"]!)
let checkout=try client.createCheckout(amountUsd:"25.00",orderReference:"ORDER-1001",idempotencyKey:"checkout-ORDER-1001")
// Persist id and checkout_url before opening checkout.
print(try client.getCheckout(checkout["id"] as! String))
