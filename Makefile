# Build mochiws native plugin.
#   Windows: builds src/mochiws.c (WinHTTP). ENGINE_INC must hold mbjs.h + mbjs_runtime.h.
#   POSIX (Linux/Android ARM): builds src/mochiws_portable.c (RFC 6455 over BSD
#     sockets + OpenSSL TLS; needs OpenSSL headers + -lssl -lcrypto).
ENGINE_INC ?= ../libmochiberry
OPENSSL_INC ?= /usr/include
TARGET ?= mochi_modules/lib/mochiws_x86_64.dll

.PHONY: build build-posix clean

build:
	gcc -shared -O2 -o $(TARGET) mochi_modules/src/mochiws.c -I$(ENGINE_INC) -Imochi_modules/include

build-posix:
	clang -O2 -fPIC -shared -o mochi_modules/lib/mochiws_aarch64.so \
	  mochi_modules/src/mochiws_portable.c -I$(ENGINE_INC) -Imochi_modules/include -I$(OPENSSL_INC) -lssl -lcrypto

clean:
	rm -f mochi_modules/lib/*.dll mochi_modules/lib/*.so mochi_modules/lib/*.dylib
