Compile the bundled C bridge first: `cc -fPIC -c c/paysig.c -o paysig.o` (libcurl + OpenSSL development headers required).
Linux: `swiftc -import-objc-header c/paysig.h PaySigServer.swift main.swift paysig.o -lcurl -lcrypto -o example`. Apple-native compilation has not been validated. This server bridge is separate from PaySig's iOS merchant package.
