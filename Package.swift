// swift-tools-version: 5.9
import PackageDescription
let package = Package(name: "PaySigServer", platforms: [.macOS(.v12)], products: [.library(name: "PaySigServer", targets: ["PaySigServer"])], targets: [
 .systemLibrary(name: "CCurl", pkgConfig: "libcurl", providers: [.apt(["libcurl4-openssl-dev"]), .brew(["curl"])]),
 .systemLibrary(name: "COpenSSL", pkgConfig: "openssl", providers: [.apt(["libssl-dev"]), .brew(["openssl@3"])]),
 .target(name: "CPaySig", dependencies: ["CCurl", "COpenSSL"], linkerSettings: [.linkedLibrary("curl"), .linkedLibrary("crypto")]),
 .target(name: "PaySigServer", dependencies: ["CPaySig"])
])
