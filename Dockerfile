# One image for the ringing server and the mock phone.
#   docker build -t homephone .               (runtime image)
#   docker build --target test -t homephone-test .
FROM python:3.12-slim AS base
ENV PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1 PIP_NO_CACHE_DIR=1
WORKDIR /app
COPY pyproject.toml README.md LICENSE ./
COPY src ./src
RUN pip install ".[server]" && useradd --create-home homephone \
    && mkdir /data && chown homephone /data
ENV HOMEPHONE_HOUSEHOLDS=/data/households.json \
    HOMEPHONE_KEYFILE=/data/device-key.json

# Test image: the same, plus pytest and the test suite.
FROM base AS test
RUN pip install pytest pytest-asyncio httpx
COPY tests ./tests
USER homephone
CMD ["python", "-m", "pytest", "-q", "-p", "no:cacheprovider"]

# The C phone (phone-c/), built and unit-tested on Debian: the same steps as
# scripts/build-c.sh on the Pi.   docker build --target c-build .
FROM debian:bookworm-slim AS c-build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates libasound2-dev python3 python3-jsonschema python3-jinja2 \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY phone-c ./phone-c
RUN cmake -S phone-c -B build-c -DCMAKE_BUILD_TYPE=Release -DHP_WITH_ALSA=ON \
    && cmake --build build-c -j"$(nproc)" && build-c/test_core

# Runtime image (the default, last stage).
FROM base AS runtime
USER homephone
EXPOSE 8080
CMD ["homephone-server", "run"]
