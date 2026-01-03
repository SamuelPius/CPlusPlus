#
# TransCore Dubai Zone Controller
#
FROM ubuntu:22.04
LABEL maintainer="Samuel Pius <samuel.pius@transcore.com>"

# Install the required tools
ENV LANG=C
RUN DEBIAN_FRONTEND=noninteractive apt update -y -q
RUN DEBIAN_FRONTEND=noninteractive apt install -y -q build-essential git-core libtool autotools-dev autoconf automake cmake valgrind pkg-config wget unzip libkrb5-dev libcurl4-openssl-dev libunwind-dev mono-runtime bison

# ensure build dir
RUN mkdir -p /build

# Install NaturalDocs
RUN wget https://www.naturaldocs.org/download/natural_docs/2.2/Natural_Docs_2.2.zip
RUN unzip -qq Natural_Docs_2.2.zip
RUN echo '#!/bin/sh\n\
export LD_LIBRARY_PATH="/Natural Docs:$LD_LIBRARY_PATH"\n\
exec mono "/Natural Docs/NaturalDocs.exe" "$@"' > /usr/local/bin/naturaldocs
RUN chmod u+x /usr/local/bin/naturaldocs

# Build and install ZeroMQ v4.2.5
RUN git -c http.version=HTTP/1.1 clone --quiet --branch v4.2.5 --depth 1 https://github.com/zeromq/libzmq.git /build/zeromq
WORKDIR /build/zeromq
#RUN git checkout --quiet tags/v4.2.5
RUN ./autogen.sh 2> /dev/null
RUN ./configure --quiet --without-docs
RUN make
RUN make install
RUN ldconfig
WORKDIR /build

# Build and install CZMQ v4.1.1
RUN git -c http.version=HTTP/1.1 clone --quiet --branch v4.1.1 --depth 1 https://github.com/zeromq/czmq.git /build/czmq
WORKDIR /build/czmq
#RUN git checkout --quiet tags/v4.1.1
RUN ./autogen.sh 2> /dev/null
RUN ./configure --quiet --without-docs
RUN make
RUN make install
RUN ldconfig
WORKDIR /build

# Build and install libconfig v1.7.2
RUN git -c http.version=HTTP/1.1 clone --quiet --branch v1.7.2 --depth 1 https://github.com/hyperrealm/libconfig.git /build/libconfig
WORKDIR /build/libconfig
# RUN git checkout --quiet tags/v1.7.2
RUN autoreconf 2> /dev/null
RUN ./configure --quiet --disable-cxx --disable-examples > /dev/null
RUN sed -i -e 's/tests //g' -e 's/doc //g' Makefile
RUN make
RUN make install
RUN ldconfig
WORKDIR /build

# Build and install jansson v2.14
RUN wget https://github.com/akheron/jansson/releases/download/v2.14/jansson-2.14.tar.gz
RUN tar -zxf jansson-2.14.tar.gz
WORKDIR /build/jansson-2.14
RUN ./configure
RUN make
RUN make install
RUN ldconfig
WORKDIR /build

# Build and install cmocka v1.1.5
RUN wget https://cmocka.org/files/1.1/cmocka-1.1.5.tar.xz
RUN xzcat cmocka-1.1.5.tar.xz | tar -xf-
WORKDIR /build/cmocka-1.1.5
RUN mkdir build
WORKDIR build
RUN cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Debug ..
RUN make
RUN make install
RUN ldconfig
WORKDIR /
