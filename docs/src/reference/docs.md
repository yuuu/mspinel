---
layout: doc
title: This site
description: How the documentation is written, translated and built.
---

The site is in `docs/` of the repository. It is built with
[Bridgetown](https://www.bridgetownrb.com) and searched with
[Pagefind](https://pagefind.app).

```sh
cd docs
bundle install
npm ci
bin/bridgetown start     # http://localhost:4000, without search
bundle exec rake         # build into docs/output/
bundle exec rake serve   # build, and serve it with search
```

## English and Japanese

Every page has two files, `tasks.md` in English and `tasks.ja.md` in Japanese,
served as `/guides/tasks/` and `/ja/guides/tasks/`. The build stops when one of
them is missing, so change both together.

| Path | What it holds |
|---|---|
| `src/**/*.md` | the pages |
| `src/_data/sidebar.yml` | the sidebar in order, titles in both languages |
| `src/_locales/` | the words of the buttons and the footer |
| `src/_data/board_layouts.yml` | where each board's pins are drawn |
| `frontend/styles/` | the CSS |

Link between pages with relative links (`../tasks/`), which stay in the
reader's language.

## The drawings of the boards

What is on which pin is read from `boards/<name>/board.rb` when the site is
built. A page shows a part of the board when its front matter names constants:

```yaml
pins: [I2C_SDA, I2C_SCL]
```

`pins: all` shows the whole board.

A new board needs an entry in `board_layouts.yml`, or the build stops.
