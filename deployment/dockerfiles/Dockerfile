# ================================
# Stage 1: Build Stage
# ================================
FROM alpine:latest AS builder

# Install build dependencies
RUN apk add --no-cache \
    git \
    gcc \
    g++ \
    cmake \
    make \
    linux-headers \
    libuuid \
    util-linux-dev \
    zlib-dev \
    openssl-dev \
    mariadb-dev \
    mariadb-connector-c-dev \
    jsoncpp-dev \
    yaml-cpp-dev \
    wget

# Install Drogon Framework with MySQL support
WORKDIR /tmp
RUN git clone https://github.com/drogonframework/drogon.git && \
    cd drogon && \
    git submodule update --init && \
    mkdir build && \
    cd build && \
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_MYSQL=ON \
        -DBUILD_POSTGRESQL=OFF \
        -DBUILD_REDIS=OFF \
        -DBUILD_SQLITE=OFF && \
    make -j$(nproc) && \
    make install && \
    cd ../.. && \
    rm -rf drogon

# Set working directory for application
WORKDIR /app

# Copy source code
COPY . .

# Build application
RUN mkdir -p build && \
    cd build && \
    cmake .. && \
    make -j$(nproc)

# ================================
# Stage 2: Runtime Stage (Alpine)
# ================================
FROM alpine:latest

# Install runtime dependencies only
RUN apk add --no-cache \
    libstdc++ \
    libgcc \
    libuuid \
    zlib \
    openssl \
    mariadb-connector-c \
    jsoncpp \
    yaml-cpp \
    wget

# Create app user for security
RUN addgroup -S appgroup && adduser -S appuser -G appgroup

# Set working directory
WORKDIR /app

# Copy binary and necessary files from builder
COPY --from=builder /app/build/drogon_boilerplate /app/drogon_boilerplate
COPY --from=builder /app/.env /app/.env
COPY --from=builder /app/config /app/config
COPY --from=builder /app/migrations /app/migrations

# Copy Drogon shared libraries
COPY --from=builder /usr/local/lib/libdrogon.so* /usr/local/lib/
COPY --from=builder /usr/local/lib/libtrantor.so* /usr/local/lib/

# Create uploads directory only (logs go to stdout/stderr)
RUN mkdir -p /app/uploads/tmp && \
    chown -R appuser:appgroup /app

# Update library path
ENV LD_LIBRARY_PATH=/usr/local/lib:$LD_LIBRARY_PATH

# Switch to non-root user
USER appuser

# Expose application port
EXPOSE 8081

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD wget --no-verbose --tries=1 --spider http://localhost:8081/in/health || exit 1

# Start application
CMD ["./drogon_boilerplate", "http", "serve"]
