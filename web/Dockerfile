FROM node:24-bookworm-slim@sha256:57701ab7c5e907b8a28c043c4ae5dad66156fc2016bc05602f07d688cf2c0202 AS frontend
WORKDIR /site
COPY web/site/package*.json ./
RUN npm ci --no-audit --no-fund
COPY web/site/ ./
RUN npm run build

FROM ghcr.io/astral-sh/uv:0.9.18-python3.12-bookworm-slim@sha256:0b074d1ae15f5c3f1861354917d356e5afbd5a4c53c1190e81ad2f2add46e45b
WORKDIR /app
COPY pyproject.toml uv.lock ./
RUN uv sync --locked --no-dev --no-install-project --no-cache
COPY bin/harness bin/python-env ./bin/
COPY tools/python/harness ./tools/python/harness/
COPY web/public-status.json.gz ./web/
COPY --from=frontend /site/dist ./web/dist/
ENV PYTHONDONTWRITEBYTECODE=1
ENTRYPOINT ["bin/harness"]
