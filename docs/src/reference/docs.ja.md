---
layout: doc
title: このサイトについて
description: ドキュメントの書き方、翻訳、ビルドの方法です。
---

このサイトのソースは、リポジトリの`docs/`にあります。[Bridgetown](https://www.bridgetownrb.com)で作り、検索には[Pagefind](https://pagefind.app)を使っています。

```sh
cd docs
bundle install
npm ci
bin/bridgetown start     # http://localhost:4000（検索なし）
bundle exec rake         # docs/output/にビルドする
bundle exec rake serve   # ビルドして、検索付きで配信する
```

## 英語と日本語

各ページは、英語の`tasks.md`と日本語の`tasks.ja.md`のように2つのファイルで構成します。URLは`/guides/tasks/`と`/ja/guides/tasks/`になります。片方が欠けているとビルドが止まるので、必ず両方を更新してください。

| パス | 内容 |
|---|---|
| `src/**/*.md` | 各ページ |
| `src/_data/sidebar.yml` | サイドバーの並び順と、両言語のタイトル |
| `src/_locales/` | ボタンやフッターの文言 |
| `src/_data/board_layouts.yml` | 図でのピンの並び順 |
| `frontend/styles/` | CSS |

ページ間のリンクは、`../tasks/`のような相対リンクで書きます。読者が選んだ言語のまま移動できます。

## ボードの図

どのピンに何があるかは、サイトのビルド時に`boards/<名前>/board.rb`から読み込みます。front matterに定数名を書くと、ボードのその部分がページに表示されます。

```yaml
pins: [I2C_SDA, I2C_SCL]
```

`pins: all`と書くと、ボード全体を表示します。

ボードを追加したら、`board_layouts.yml`にも書き足してください。足りないとビルドが止まります。
