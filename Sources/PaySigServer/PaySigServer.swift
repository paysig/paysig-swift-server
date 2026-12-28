import CPaySig
import Foundation
/// Server-side C/OpenSSL/libcurl bridge. Do not link project secrets into an iOS app.
public struct PaySigServer {
 private let key:String
 private let secret:String
 public init(key:String,secret:String){self.key=key;self.secret=secret}
 public static func sign(secret:String,timestamp:String,nonce:String,method:String,path:String,body:String,idempotency:String)throws->String {
  var output=[CChar](repeating:0,count:65)
  let result=paysig_sign(secret,timestamp,nonce,method,path,body,idempotency,&output)
  guard result==0 else {throw NSError(domain:"PaySig",code:1)}
  return output.withUnsafeBufferPointer {String(cString:$0.baseAddress!)}
 }
 public func request(method:String,path:String,body:String="",idempotency:String="")throws->[String:Any] {
  var output:UnsafeMutablePointer<CChar>?;var status:CLong=0
  let result=paysig_request(key,secret,method,path,body,idempotency,&output,&status)
  guard result==0,let raw=output else {throw NSError(domain:"PaySig",code:Int(status),userInfo:[NSLocalizedDescriptionKey:"PaySig request failed"])}
  defer {paysig_free(raw)}
  guard let data=String(cString:raw).data(using:.utf8),let object=try JSONSerialization.jsonObject(with:data) as? [String:Any] else {throw NSError(domain:"PaySig",code:2)}
  return object
 }
 public func createCheckout(amountUsd:String,orderReference:String,idempotencyKey:String)throws->[String:Any] {
  let data=try JSONSerialization.data(withJSONObject:["amount_usd":amountUsd,"order_reference":orderReference],options:[.sortedKeys])
  return try request(method:"POST",path:"/api/v2/checkouts",body:String(decoding:data,as:UTF8.self),idempotency:idempotencyKey)
 }
 public func getCheckout(_ id:String)throws->[String:Any] {try request(method:"GET",path:"/api/v2/checkouts/"+id)}
}
