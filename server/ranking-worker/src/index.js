import { D1Repo } from "./d1repo.js";
import { allowRequest, expire, remove, submit } from "./service.js";
import { buildPublicDocument, sha256Hex, validateDelete, validateSubmit } from "./ranking.js";

const MAX_BODY = 2048;

const json = (status, body) =>
  new Response(JSON.stringify(body), { status, headers: { "Content-Type": "application/json" } });

async function handle(request, env) {
  const url = new URL(request.url);
  if (url.pathname === "/health") return json(200, { ok: true });
  if (request.method === "GET" && url.pathname === "/ranking.json") {
    const now = Math.floor(Date.now() / 1000);
    const repo = new D1Repo(env.DB);
    const doc = buildPublicDocument(await repo.publicPlayers(now), now);
    return new Response(JSON.stringify(doc), {
      headers: { "Content-Type": "application/json", "Cache-Control": "no-store" },
    });
  }
  if (request.method !== "POST" || (url.pathname !== "/submit" && url.pathname !== "/delete")) {
    return json(404, { error: "not_found" });
  }

  const text = await request.text();
  if (text.length > MAX_BODY) return json(400, { error: "invalid" });
  let body;
  try { body = JSON.parse(text); } catch { return json(400, { error: "invalid" }); }

  const isSubmit = url.pathname === "/submit";
  const parsed = isSubmit ? validateSubmit(body) : validateDelete(body);
  if (!parsed.ok) return json(400, { error: parsed.error });

  const repo = new D1Repo(env.DB);
  const now = Math.floor(Date.now() / 1000);
  const ip = request.headers.get("CF-Connecting-IP") || "unknown";
  if (!(await allowRequest(repo, await sha256Hex(ip), now))) return json(429, { error: "rate_limited" });

  const result = isSubmit ? await submit(repo, parsed.value, now) : await remove(repo, parsed.value, now);
  return json(result.status, result.body);
}

export default {
  async fetch(request, env) {
    try { return await handle(request, env); }
    catch (e) { console.error("unhandled", e && e.message); return json(500, { error: "server_error" }); }
  },

  // Every 5 minutes: expire old entries and drop old rate-limit rows.
  async scheduled(_event, env, ctx) {
    const repo = new D1Repo(env.DB);
    const now = Math.floor(Date.now() / 1000);
    ctx.waitUntil((async () => {
      await expire(repo, now);
      await repo.purgeRate(new Date((now - 2 * 86400) * 1000).toISOString().slice(0, 10));
    })());
  },
};
