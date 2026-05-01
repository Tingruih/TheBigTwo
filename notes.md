# C++ 學習筆記

## 1. 標頭檔引用

看到影片一開始通常都會先寫 `#include`，這個就是把需要用到的工具先引進來。

```cpp
#include <iostream>
#include <vector>
#include <algorithm>
```

`<iostream>`：可以用 `cin`、`cout`。

`<vector>`：可以用 `vector`，很像比較好用、大小可以變的陣列。

`<algorithm>`：可以用 `sort`、`find`、`shuffle` 這些現成工具。

如果是自己寫的檔案，就用雙引號：

```cpp
#include "player.h"
#include "card.h"
#include "rule.h"
```

我自己的理解：

- `< >` 通常是 C++ 內建或標準函式庫。
- `" "` 通常是自己專案裡的檔案。
- `.h` 通常放宣告，`.cpp` 放實作。
- 如果專案變大，把東西全部寫在 `main.cpp` 會很亂，所以要拆檔案。

簡單例子：

```cpp
// player.h
class Player {
public:
    Player(int id);
    void addCard(int cardID);
};
```

```cpp
// player.cpp
Player::Player(int id){
    this->id = id;
}

void Player::addCard(int cardID){
    cards.push_back(cardID);
}
```

小提醒：

- 有宣告但沒有實作，編譯時可能會出現連結錯誤。
- 編譯多檔案專案時，不能只編 `main.cpp`，其他 `.cpp` 也要一起編。

## 2. `cin`、`cout`、`getline` 和字串處理

`cout` 是輸出，`cin` 是輸入。

```cpp
int totalPlayer;
cout << "How many players?";
cin >> totalPlayer;
```

如果只是輸入一個數字，用 `cin` 很方便。

但如果玩家要一次輸入很多張牌，例如：

```txt
1 3 5
```

這種情況就比較適合用 `getline`，先把整行讀進來。

```cpp
string line;
getline(cin >> ws, line);
```

我看到 `cin >> ws` 的時候一開始有點卡，後來理解成：先把前面留下來的空白或換行吃掉，這樣 `getline` 才不會讀到空行。

如果要把整行拆成一個一個數字，可以用 `istringstream`：

```cpp
istringstream input(line);
int index;

while (input >> index){
    selectedCards.push_back(cards[index - 1]);
}
```

這個在大老二很有用，因為玩家可以輸入 `1 2 3 4 5` 來選五張牌。

我需要記得檢查：

- 玩家有沒有輸入超出範圍的索引。
- 有沒有重複選同一張牌。
- 有沒有輸入奇怪的文字。
- 如果 table 是空的，就不能 pass。

例子：

```cpp
if (index < 1 || index > cards.size()){
    cout << "Invalid input" << endl;
}
```

小提醒：

- `cin >>` 讀到空白就停。
- `getline` 會讀一整行。
- 需要處理一整行輸入時，`getline` 比較好用。

## 3. `<vector>` 和 `<algorithm>`

`vector` 很像可以自動變長的陣列。做牌類遊戲時很好用，因為手牌會一直增加、減少。

宣告：

```cpp
vector<int> cards;
```

加入一張牌：

```cpp
cards.push_back(cardID);
```

刪除一張牌：

```cpp
cards.erase(cards.begin() + index);
```

清空：

```cpp
cards.clear();
```

判斷是不是空的：

```cpp
if (cards.empty()){
    cout << "no cards" << endl;
}
```

取得大小：

```cpp
cards.size();
```

我在大老二專案裡把手牌存成：

```cpp
vector<int> cards;
```

每張牌用一個整數表示，這樣比較好排序、比較大小。

`<algorithm>` 裡面有很多很好用的函式。

排序：

```cpp
sort(cards.begin(), cards.end());
```

尋找某張牌：

```cpp
find(cards.begin(), cards.end(), 0);
```

洗牌：

```cpp
std::shuffle(card, card + 52, rng);
```

我覺得要特別記的是 `erase`。刪掉 vector 裡面的東西後，後面的元素會往前補，所以如果一次要刪很多張牌，最好從後面開始刪。

```cpp
for (int i = selectedIndexes.size() - 1; i >= 0; i--){
    removeCard(selectedIndexes[i]);
}
```

不然可能本來想刪第 2 張和第 4 張，結果刪完第 2 張後，第 4 張的位置已經變了。

小提醒：

- `vector.size()` 回傳的是 `size_t`，不是普通的 `int`。
- 如果拿來跟 `int` 比較，有時要轉型。

```cpp
if (index <= static_cast<int>(cards.size())){
    // ok
}
```

## 4. `class`、建構子、解構子和繼承

C++ 比 C 多了物件導向，可以用 `class` 把資料和功能包在一起。

例如 Player 可以寫成：

```cpp
class Player {
private:
    int id;
    int score;
    vector<int> cards;

public:
    Player(int id);
    void addCard(int cardID);
    int getScore() const;
};
```

我的理解：

- `private`：外面不能直接碰，避免亂改資料。
- `public`：外面可以呼叫，像是提供按鈕給外部使用。

建構子是在物件建立時自動執行。

```cpp
Player::Player(int id): id(id), score(0) {}
```

這種冒號後面的寫法叫初始化列表。影片裡說這比先建立再賦值更正式，也比較適合 C++。

解構子是物件被消滅時自動執行。

```cpp
class Example {
public:
    ~Example(){
        cout << "delete object" << endl;
    }
};
```

目前我的專案大多用 `vector`，它會自己管理記憶體，所以沒有特別需要自己寫解構子。但我還是要知道它是幹嘛的。

繼承的例子：

```cpp
class Bot : public Player {
public:
    Bot(const Player& player);
    vector<int> choosePlay(const Hand& tableHand, bool firstPlay) const;
};
```

`Bot : public Player` 的意思是 Bot 也是一種 Player，所以可以沿用 Player 的功能，再多加自動出牌。

我在專案中的理解：

- `Player`：負責一般玩家資料。
- `Bot`：繼承 Player，再加上電腦判斷要出什麼牌。
- `GameManager`：管理整個遊戲流程。
- `Rule`：專門判斷規則。
- `Card`：處理牌組和顯示。

小提醒：

- class 裡的資料不要全部開 public，不然之後很容易亂掉。
- 建構子適合拿來設定初始值。
- 繼承不是為了炫技，是為了表示「某個東西本來就是另一種東西」。

## 5. `static`、`const`、`static const`

這三個我覺得滿容易混在一起，所以分開記。

### `const`

`const` 代表不能改。

```cpp
const int maxPlayer = 4;
```

如果函式不應該修改資料，也可以用 `const`。

```cpp
void printCards(const vector<int>& cards){
    // 只能讀 cards，不能改 cards
}
```

class 裡如果某個函式不會改物件內容，可以在後面加 `const`。

```cpp
int Player::getScore() const{
    return score;
}
```

我的理解：這是在跟編譯器說「放心，這個函式只是讀資料」。

### `static`

`static` 表示這個東西屬於 class，不屬於某一個物件。

像規則判斷其實不需要真的建立一個 Rule 物件，所以可以寫成 static function。

```cpp
Hand Rule::evaluate(const vector<int>& played);
bool Rule::beat(const Hand& player, const Hand& table);
```

使用時可以直接：

```cpp
Hand hand = Rule::evaluate(played);
```

不用：

```cpp
Rule rule;
rule.evaluate(played);
```

### `static const`

如果某個資料是固定的，而且所有物件都一樣，就很適合用 `static const`。

例如花色和點數：

```cpp
const string Card::suit[4] = {"♣", "♦", "♥", "♠"};
const string Card::rank[13] = {"3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A", "2"};
```

這些東西不需要每副牌都存一份，因為花色和點數本來就是固定的。

小提醒：

- `const`：不能改。
- `static`：屬於 class，不屬於某個物件。
- `static const`：所有物件共用，而且不能改。
- static 成員如果只在 `.h` 宣告，常常還要在 `.cpp` 定義。

## 6. Call by value、address、reference

這個是我覺得完成專案前一定要搞懂的東西，因為跟 class、vector、效能都有關。

### Call by value

傳值，會複製一份。

```cpp
void change(int x){
    x = 10;
}

int a = 5;
change(a);
```

這樣 `a` 還是 5，因為改到的是複製品。

適合用在 int、char、bool 這種小資料。

### Call by address

傳位址，用 pointer。

```cpp
void change(int* x){
    *x = 10;
}

int a = 5;
change(&a);
```

這樣 `a` 會變 10。

我對 pointer 的感覺是很強，但也比較容易寫錯，因為要注意 `*`、`&`，還有可能是空指標。

### Call by reference

傳參考，像是幫原本變數取另一個名字。

```cpp
void change(int& x){
    x = 10;
}

int a = 5;
change(a);
```

這樣 `a` 也會變 10。

reference 用起來比 pointer 直覺一點。

### Const reference

如果東西很大，不想複製，但也不想改它，就用 const reference。

```cpp
void printCards(const vector<int>& cards){
    for (int card : cards){
        cout << card << endl;
    }
}
```

這樣不會複製整個 vector，也不會改到原本的 cards。

在我的專案中常看到：

```cpp
const vector<int>& Player::getCards() const{
    return cards;
}
```

意思是外面可以看玩家手牌，但不能直接改玩家手牌。

如果真的要修改原本物件，就要用一般 reference：

```cpp
Player& player = players[playerID - 1];
player.removeCardsById(played);
```

如果寫成這樣：

```cpp
Player player = players[playerID - 1];
```

就會變成複製一份 Player。改這個 player，不會改到原本 vector 裡的玩家。

小提醒：

- 小資料可以 call by value。
- 大資料通常不要直接複製。
- 只讀資料用 `const reference`。
- 要改原本資料用 reference。
- class 物件被複製時，要小心自己改到的是不是原本那份。

## 最後整理

完成大老二專案前，我主要需要補這些 C++ 觀念：

- `#include` 和多檔案專案結構。
- `cin`、`cout`、`getline`、`istringstream`。
- `vector` 的新增、刪除、排序、搜尋。
- `class` 的封裝、建構子、繼承。
- `const` 和 `static` 的差別。
- call by value、address、reference。

這些東西看起來是分開的語法，但放到專案裡會一起出現。像大老二遊戲裡，玩家手牌需要 `vector`，牌型判斷需要 `Rule` class，出牌檢查需要 reference 傳資料，畫面互動又需要 `getline` 和字串處理。所以我不能只背語法，還要知道它們在實際專案裡什麼時候會用到。
