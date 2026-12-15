ARG ALPINE_VERSION=3.22.1
FROM alpine:${ALPINE_VERSION}

ARG INETUTILS_URL="https://ftp.gnu.org/gnu/inetutils/inetutils-2.0.tar.gz"

RUN set -eu \
    && addgroup -S user \
    && adduser -S -D -G user -s /sbin/nologin user

RUN set -eux \
    && apk add --no-cache \
        build-base \
        linux-headers

RUN set -eu \
    && tmp_dir="$(mktemp -d)" \
    && wget -O "${tmp_dir}/inetutils-2.0.tar.xz" ${INETUTILS_URL} \
    && tar -xzf "${tmp_dir}/inetutils-2.0.tar.xz" -C "${tmp_dir}" \
    && cd "${tmp_dir}/inetutils-2.0" \
    && ./configure \
    && make install \
    && rm -rf "$tmp_dir"

CMD [ "sleep", "infinity" ]

# Not making this distroless as we need console.