# Qt Unused Classes

GitHub にもブログにも使用例が見つからなかった Qt のクラスを、2 つ使ってみるサンプルです。

| プログラム | クラス | していること |
|---|---|---|
| `form-data-builder` | `QFormDataBuilder`（Qt 6.8 から、Qt Network） | 文字の欄 1 つとファイル 1 つを `multipart/form-data` で POST します。同じプロセスの中に立てたサーバーが、受け取ったリクエストの本体を出力します。比べるために、同じ内容を `QHttpMultiPart` だけで書いた場合と、ファイル名の書き方を `StrictRfc7578` にした場合も送ります |
| `atomic-scoped-value-rollback` | `QAtomicScopedValueRollback`（Qt 6.7 から、Qt Core） | `std::atomic<bool>` の「取り込み中」の印を、関数の中だけ `true` にします。途中の `return`、例外、別のスレッドからの読み出し、`commit()` の 4 つの場合の値を出力します |

## 必要なもの

- Qt 6.8 以降（Qt Core と Qt Network）
- CMake 3.16 以降、Ninja、C++17 のコンパイラ

## ビルドと実行

```sh
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/gcc_64
cmake --build build
./build/form-data-builder
./build/atomic-scoped-value-rollback
```

## 出力

Qt 6.12.1 で、Linux と Windows（MSVC 2022）の両方で実行しました。Linux では Qt 6.9.3 でも実行しました。

`form-data-builder` の Qt 6.12.1 での出力です。区切りの文字列は実行のたびに変わるので、`…` で省略しています。Qt 6.9.3 では、`Content-Type: multipart/form-data` の行が `content-type: multipart/form-data` と小文字で始まります。ほかは同じです。

```
=== QFormDataBuilder ===
POST /upload HTTP/1.1
Content-Type: multipart/form-data; boundary="boundary_.oOo._…"

--boundary_.oOo._…
content-type: text/plain
content-disposition: form-data; name="title"

Qt Advent Calendar
--boundary_.oOo._…
content-type: text/plain
content-disposition: form-data; name="memo"; filename="メモ.txt"; filename*=UTF-8''%E3%83%A1%E3%83%A2.txt

ツリーの飾りを買う
--boundary_.oOo._…--

=== QHttpMultiPart だけで書いた場合 ===
POST /upload HTTP/1.1
Content-Type: multipart/form-data; boundary="boundary_.oOo._…"

--boundary_.oOo._…
content-disposition: form-data; name="title"

Qt Advent Calendar
--boundary_.oOo._…
content-type: text/plain
content-disposition: form-data; name="memo"; filename="メモ.txt"

ツリーの飾りを買う
--boundary_.oOo._…--

=== ファイル名の書き方を変える (StrictRfc7578) ===
POST /upload HTTP/1.1
Content-Type: multipart/form-data; boundary="boundary_.oOo._…"

--boundary_.oOo._…
content-type: text/plain
content-disposition: form-data; name="memo"; filename="%E3%83%A1%E3%83%A2.txt"

ツリーの飾りを買う
--boundary_.oOo._…--
```

`atomic-scoped-value-rollback` の出力です。

```
見つからないファイル（途中の return）
  関数の中: true
  関数の後: false
壊れたファイル（例外）
  関数の中: true
  例外: 壊れたファイル
  関数の後: false
別のスレッドから読む
  処理の途中: true
  処理の後: false
commit()
  全部ある: true 2
  途中で失敗: false 2
```

## 注意

- `QAtomicScopedValueRollback` は、変数を書き換えるスレッドが 1 つのときに使います。2 つのスレッドが同じ変数に同時に使うと、後から始めたほうが、先に入った値を「元の値」として覚えます。こちらが後に終わると、その値に戻すので、元の値には戻りません
- 「使用例が見つからなかった」は、2026 年 12 月 17 日に、GitHub のコード検索と、Qiita、Zenn の記事の検索で調べた結果です。Qt 自身のソースの写しと、バインディングなどの生成物は除いています。検索に掛からないコードもあるので、誰も使っていないとは言えません
