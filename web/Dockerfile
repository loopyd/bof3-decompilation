FROM ghcr.io/astral-sh/uv:0.9.18-python3.12-bookworm-slim@sha256:0b074d1ae15f5c3f1861354917d356e5afbd5a4c53c1190e81ad2f2add46e45b
WORKDIR /app
COPY pyproject.toml uv.lock ./
RUN uv sync --locked --no-dev --no-install-project --no-cache
COPY bin/harness bin/python-env ./bin/
COPY tools/python/harness ./tools/python/harness/
COPY web/index.html web/style.css web/app.js web/binary-map.js web/bof3-logo.webp web/public-status.json.gz ./web/
ENV PYTHONDONTWRITEBYTECODE=1
ENTRYPOINT ["bin/harness"]
