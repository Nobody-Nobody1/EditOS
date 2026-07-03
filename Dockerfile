FROM alpine:latest

RUN apk add bash make gcc g++ nasm qemu-system-x86_64 \
    linux-headers musl-dev cpio gzip

WORKDIR /workspace/EditOS

COPY . .
