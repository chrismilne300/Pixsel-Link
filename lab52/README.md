# Lab52 — periodic ownership guard

Lab51 pending at start. Generic pg_tick previously ignored ownership when inactive even if idle advertisement was driving. Now it aborts/releases when advertised and ownership is not PG_ADAPTER. Adds two injected ownership loss cases (unknown/host) in one group; 19 total groups expected. Workflow commit 1996dec22ed64afb2bad39595fce36d870632c4a pending. Caller must still supply independently verified ownership and invoke tick; no autonomous electrical protection, timing, full startup or production integration established.
