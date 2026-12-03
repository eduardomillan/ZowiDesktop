# Cloudflare + GitHub token — step-by-step guide (for beginners)

> **Update:** the new Worker serves the ranking directly from D1 and no longer
> needs a GitHub token. The instructions below about creating or renewing the
> token and publishing to GitHub are historical; do not follow them for the new
> deployment. See `server/ranking-worker/README.md`. Keep the existing D1
> database and deploy with `npx wrangler deploy`; after checking the new
> endpoint, the old token can be revoked and the Worker's secret removed.
> Older app versions will continue to see the last GitHub copy until they are
> updated or their URL is reconfigured.

> What this is for: the **world ranking** needs a small "intermediary" on the
> Internet to receive scores, check that they are reasonable and publish them.
> That intermediary is a **Cloudflare Worker** (free). To publish the ranking
> on your GitHub page it needs a **key** (a GitHub *token*) that is stored
> **only in Cloudflare**, never in the application or repository.
>
> What you need to do: parts **A** (Cloudflare account) and **B** (GitHub token).
> What I do: the Worker and app code. We will do parts **C** and **D** (create
> the database and deploy) together when the code is ready.
>
> Golden rule: **the token is like a password. Never paste it in a chat
> (including with me), a commit or a document.** If it leaks, see
> "If something goes wrong".

## Contents

- [A. Cloudflare account](#a-cloudflare-account)
- [B. GitHub token (historical)](#b-github-token)
- [C. Tools on your computer](#c-tools-on-your-computer)
- [D. Prepare and deploy the Worker (we will do this together)](#d-prepare-and-deploy-the-worker-we-will-do-this-together)
- [What you need to share with me and what NOT to share](#what-you-need-to-share-with-me-and-what-not-to-share)
- [If something goes wrong](#if-something-goes-wrong)
- [Free plan limits](#free-plan-limits)

---

## A. Cloudflare account

You do not need your own domain or a card for the free Workers plan (if you are
ever asked for one, it is **not** necessary for this use; you can stop and let
me know).

1. Open <https://dash.cloudflare.com/sign-up> in your browser.
2. Enter your **email** and a **long password** (preferably with a password
   manager). Click *Sign up*.
3. Cloudflare sends a **verification email**. Open it and click the confirmation
   link.
4. Sign in at <https://dash.cloudflare.com>. If offered "add a site/domain",
   **skip it** (*Skip* / *Go to dashboard*): it is not needed.
5. **Enable two-factor authentication (2FA)**: at the top right, your profile →
   *My Profile* → *Authentication* → *Two-Factor Authentication* → follow the
   steps with your authenticator app (for example on your phone). Save the
   **recovery codes**.
6. Find **Workers & Pages** in the sidebar (depending on the dashboard version,
   it may be under "Compute" or "Build"). You will see that it is on the
   **free plan (Free)**.

What you should see when finished: the Cloudflare dashboard with *Workers &
Pages* available and 2FA enabled on your account.

## B. GitHub token (historical)

**HISTORICAL (NOT NEEDED). Created when the ranking was stored in Github.**

We will create a token **with the minimum permissions**: only for this
repository and only to write content. Even if it leaked, it could not affect
your other repositories or your account.

1. Sign in to <https://github.com> with your account (`eduardomillan`).
2. At the top right, click your **profile picture** → **Settings**.
3. At the bottom of the left sidebar: **Developer settings**.
4. **Personal access tokens** → **Fine-grained tokens** → **Generate new token**.
   (If GitHub asks for your password or a code, enter it.)
5. Fill in the form:
   - **Token name:** `zowi-ranking-worker`
   - **Expiration:** choose a date (for example **1 year**). Put a reminder in
     your calendar a few days before it expires to renew it.
   - **Description:** `Worker that publishes the Zowi Desktop world ranking`
   - **Resource owner:** `eduardomillan`
   - **Repository access:** select **Only select repositories** and choose
     **`eduardomillan/ZowiDesktop`** (only that one).
   - **Permissions → Repository permissions:** find **Contents** and change it
     to **Read and write**. **Do not select anything else.** (*Metadata:
     Read-only* is added automatically and is fine.)
6. At the bottom, click **Generate token**.
7. GitHub shows the token **only once** (it begins with `github_pat_...`).
   **Copy it now** and save it in your password manager as
   "Token GitHub - zowi-ranking-worker". **Do not paste it in any chat.**

What you should see when finished: `zowi-ranking-worker` under *Fine-grained
tokens*, with "Repository access: 1 repository" and its expiration date.

## C. Tools on your computer

You need **Node.js** (you already have it: your computer has `v20.20.2`; any
version 18 or later will do). Check:

```bash
node -v      # should show v18.x or later
npm -v
```

**Wrangler** is Cloudflare's command-line tool. There is no need to install it
globally: use it with `npx`:

```bash
npx wrangler --version
```

(The first time, it downloads the program and may take a little while.)

Now **connect Wrangler to your account** (once per computer):

```bash
npx wrangler login
```

A browser opens with a Cloudflare screen asking for permission (*Allow*). Click
**Allow**. Back in the terminal you will see something like `Successfully logged in`.
Check with:

```bash
npx wrangler whoami
```

It should show your email and account name.

## D. Prepare and deploy the Worker (we will do this together)

When the Worker code is in the repository (`server/ranking-worker/`), the steps
will be as follows. **You do not need to do them yet**; they are here so you
know what will happen.

1. **Create the database** (D1, like a small SQLite database in Cloudflare):

   ```bash
   cd server/ranking-worker
   npx wrangler d1 create zowi-ranking
   ```

   It shows a `database_id`. That identifier **is not secret**: I copy it into
   `wrangler.toml`.
2. **Create the tables** (I prepare the `schema.sql` file):

   ```bash
   npx wrangler d1 execute zowi-ranking --remote --file=schema.sql
   ```
3. **Save the GitHub token as a Worker secret**:

   ```bash
   npx wrangler secret put GITHUB_TOKEN
   ```

   Wrangler asks for the value: **paste the token** (it is not visible while
   pasting) and press Enter. It is stored encrypted in Cloudflare; it is not
   saved in any file.
4. **Deploy**:

   ```bash
   npx wrangler deploy
   ```

   It returns an address like `https://zowi-ranking.<your-subdomain>.workers.dev`.
   The first time, Wrangler may ask which **subdomain** you want for your
   Workers (`<your-subdomain>.workers.dev`): choose a short, easy one, for example
   `zowi`.
5. **Test** that it responds (replace the address with yours):

   ```bash
   curl -s https://zowi-ranking.<your-subdomain>.workers.dev/health
   ```

   It should answer something like `{"ok":true}`.
6. **Point the app at the Worker**: put the address in the installation
   configuration (key `ranking_online_submit_url`, the Worker's base address
   without `/submit`) and the public JSON address in `ranking_online_read_url`
   (`https://eduardomillan.github.io/ZowiDesktop/ranking/ranking.json`). I will
   tell you when the time comes.

## What you need to share with me and what NOT to share

**Yes** (not secrets):
- The **Worker address** (`https://...workers.dev`) once deployed.
- Your Workers **subdomain name** if you choose it yourself.
- Any **terminal error messages** (first check they do not contain the token).

**NO** (never):
- The **GitHub token** (`github_pat_...`).
- Your Cloudflare/GitHub password or codes.
- Screenshots showing the token.

## If something goes wrong

- **My token leaked** (I pasted it in a chat, file, etc.):
  1. GitHub → Settings → Developer settings → Fine-grained tokens → `zowi-ranking-worker`
     → **Delete** (or *Revoke*). It is immediately invalidated.
  2. Create another one by following part B.
  3. Save it in the Worker: `npx wrangler secret put GITHUB_TOKEN`.
  4. More context on this type of incident in `.local/GITHUB_TOKEN_SECURITY.md`.
- **The token has expired** (the world ranking stops updating): repeat part B
  and step 3 of D.
- **`wrangler login` does not open the browser:** copy the address shown in the
  terminal and open it manually.
- **`wrangler deploy` says something is missing from D1 or `wrangler.toml`:**
  send me the exact message; I will fix it in the repository.
- **I want to stop the world ranking now:** set `ranking_online_allowed` to
  `false` in the computers' system configuration, or delete the Worker from the
  Cloudflare dashboard (*Workers & Pages* → your Worker → *Settings* → *Delete*).

## Free plan limits

More than enough for this use:

- **Workers:** 100,000 requests per day.
- **Cron (scheduled tasks):** up to 5 per account (we will use 1 or 2).
- **D1 (database):** 5 million rows read per day, 100,000 written per day, and
  5 GB total. The ranking has at most 100 rows.
- Limits reset daily at 00:00 UTC. If they were exceeded, the Worker would
  start rejecting requests until reset (the app would continue to work locally).

Sources: Cloudflare documentation (Workers and D1) and GitHub documentation
(*fine-grained* personal access tokens).
