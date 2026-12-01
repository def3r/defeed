# *`defeed`*

> Sloperators can use AGENTS.md

Feed your head with what you want, and not the garbage that algorithm wants you
to consume to keep you addicted 

because
[you are the product](https://www.cbsnews.com/news/facebook-addictive-as-cigarettes-former-executive-says/)

## Installation
This project is uses xmake as its build tool. The dependencies (like `ftxui`)
are fetched by xmake.

To run the project, use `xmake run`, and `xmake install`
will copy the binary to `$HOME/.local/bin`.

## Config

> [!NOTE]
> A sample config is provided in `defcfg.cpp`, you can run `:import ~/path/to/defcfg.cpp`
> to import an example config.

defeed works on `xml` files and operates from `$HOME/.defeed/` directory.
The top level file that defeed reads after launch is `defeed.xml`. If you 
launch defeed without any prior configs, it will initialize a very basic
config for you.

Each `xml` file is rendered by defeed, and can be used to link other files.
Each `xml` file that is intended for defeed to be rendered,
is called `Schema` across the codebase.

Example `defeed.xml`:
```xml
<?xml version="1.0" encoding="utf-8" standalone="yes"?>
<defeed>
  <category>defeedtoplevel</category>
  <item>
    <display>News</display>
    <file>news.xml</file>
  </item>
  <item>
    <display>DM</display>
    <link>https://www.instagram.com/direct/inbox/</link>
  </item>
</defeed>
```
File mentioned under the tag `file` is the indication that if user selects this entry,
that `Schema` will be loaded to render. The files will be searched relative to `$HOME/.defeed`
dir.

If a file tag is not mentioned, `defeed` tries to find link tag, if it is present, 
it opens the link in a focused `chromium --app`.

For some sites a focused stylus css is provided, do install stylus extension
and import the styles.

Prority Order: file > rss > link

## Guide
- There are 3 modes in defeed: Normal, Cmd and Search mode.
  - Normal mode is the default mode where you can navigate
  - Cmd mode allows you to execute cmds that do not have keybinds
  - Search mode allows you to search `display` tags *nested inside the current `Schema`*
    - *Note: The search result page is a temporary page, which will not be stored in the history.*
  
- Navigate via vim keybinds (`h`, `j`, `k`, `l`, `G`, `gg`, `<c-d>`, `<c-u>`)

keybind | details |
--------|---------|
`-` / `Esc` | Move a page back in history |
`+`       | Move a page forward in history |
`l`       | Toggle logs |
`q`       | Quit current page |
`:`       | Switch to cmd mode |
`/`       | Switch to search mode |
`r`       | Fetch latest rss |
`<c-k>`   | Move focus to page vertically abv |
`<c-l>`   | Move focus to page (log menu) vertically below |

- Cmd mode inputs:

Cmd | task |
----|------|
`log` | Toggle log display |
`export [~/path/to/file]` | Export current config to a file (default: `$HOME/.defeed/config_export.cpp`) |
`import [~/path/to/file]` | Import config from a file (default: `$HOME/.defeed/config_export.cpp`) |
`q`   | Quit |
`fetch` | Fetch latest rss |
