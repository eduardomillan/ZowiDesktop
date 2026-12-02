# Zowi world-ranking Worker

Cloudflare Worker + D1 behind the optional world ranking of Zowi Desktop. The app
reads the public ranking directly from the Worker, which validates and stores scores
in D1. No GitHub token or publication to `gh-pages` is needed.

## Rules

- Player numbers are 100-999 (`Player-NNN`). **The first to register a number owns it**
  (primary key in D1). Registration returns a random 256-bit token once; only its
  SHA-256 hash is stored.
- The client sends raw bests (`zowi_says`, `mouths`, `timeline`); the server computes
  the total (references 12 / 8 / 60, 100 points each) and rejects implausible values
  (caps 100 / 100 / 726 — keep in sync with the app).
- Only the best 100 are kept. A new player must beat the 100th total; whoever drops
  out is removed and the number is freed.
- Entries expire 30 days after their last **increase** of the total.
- Rate limit: 60 requests per IP (hashed) per day.
- A cron every 5 minutes removes expired entries and old rate-limit counters.
  The read endpoint excludes expired entries even before the cron runs.

## API (JSON)

| Endpoint | Body | Replies |
|---|---|---|
| `GET /ranking.json` | | `200 {generated, players}` · current top 100, without ownership tokens |
| `/submit` | `{number, zowi_says, mouths, timeline, token?}` | `200 {token?, total, position}` · `409` number taken · `422` not qualified · `401` wrong token · `429` rate limit · `400` invalid |
| `/delete` | `{number, token}` | `200 {deleted}` · `401` · `429` · `400` |
| `GET /health` | | `200 {"ok":true}` |

`token` is omitted on the first registration and sent on every later update.

## Develop and test

```bash
cd server/ranking-worker
npm test                 # node --test, in-memory repository
npx wrangler dev         # local Worker with a local D1 (apply schema.sql first)
npx wrangler d1 execute zowi-ranking --local --file=schema.sql
```

## Deploy

For a new deployment, create the D1 database, put its id in `wrangler.toml` and
apply `schema.sql` with `--remote`. For this existing deployment, keep its D1
data: do not recreate or clear the database. Log in with `npx wrangler login`,
then run `npx wrangler deploy`. After confirming the new endpoint, the old
GitHub token can be revoked and removed from the Worker.

Deploy the Worker before distributing a build configured with its read URL.
Existing clients configured for the old GitHub Pages URL will see the last
published snapshot until they are updated or their configuration is changed.
