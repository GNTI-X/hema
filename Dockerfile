FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    libcairo2 libpango-1.0-0 libpangocairo-1.0-0 libfontconfig1 \
    librsvg2-2 libgdk-pixbuf-2.0-0 \
    libopenh264-7 libvo-aacenc0 \
    fonts-dejavu-core fonts-liberation ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY dist/hema /usr/local/bin/hema
COPY assets /app/assets
COPY skill /app/skill
COPY web/workbench /app/web/workbench
COPY examples /app/examples

EXPOSE 8787
CMD ["hema", "workbench", "8787", "/app/web/workbench"]
