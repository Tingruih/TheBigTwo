# oop/hw2 大老二實作 session 紀錄

## 紀錄目的

這份紀錄整理本次對話 session 內，所有和 oop/hw2 大老二作業有關的討論、卡點、語法疑問、設計選擇、修正方向、實際修改與未修改項目。整理目的有兩個：

- 完整保留實作過程中遇到的困難與解法
- 作為後續撰寫心得、報告與回顧設計過程的素材

本檔案刻意保留所有在對話中出現過的問題，不分大小，只要曾經討論過就記錄。

## 一、專案初始盤點

### 1. 一開始的檔案狀態

最早檢查 oop/hw2 時，先確認整體架構與缺口：

- main.cpp 只負責讀取玩家人數與局數，尚未啟動完整遊戲流程。
- card.cpp / card.h 已有基本牌組表示、洗牌與印牌功能。
- player.cpp / player.h 已有玩家資料與基本手牌操作。
- rule.cpp / rule.h 一開始是空的，後來才逐步建立。
- gameManager.cpp / gameManeger.h 一開始是空的，是整份作業最大的缺口。
- AI 檔案在早期盤點時也幾乎是空的，後續版本則變成 bot.cpp / bot.h。

### 2. 初次編譯時發現的問題

一開始曾直接編譯 oop/hw2，雖然可以成功編譯，但出現警告：

- Player 建構子沒有把 id 和 isHuman 寫進成員。
- isHuman 私有欄位未被使用。

### 3. 初次盤點後整理出的主要缺口

當時整理出的優先順序是：

1. 先補 Player 的基礎資料與介面。
2. 完成 Rule 模組，處理牌型與比大小。
3. 完成 GameManager，管理整個流程、桌面、pass、計分、排名。
4. 補人類玩家輸入與手牌顯示索引。
5. 最後再做 AI。

## 二、Player、手牌操作與 C++ 基本語法問題

### 1. remove 多張卡怎麼設計

#### 問題

想實作一次刪除多張手牌，並讓使用者輸入「從左到右看到的牌編號」。

#### 卡點

如果直接從左到右刪，前面 erase 之後，後面的索引會往前移，導致刪錯牌。

#### 解法

- 先把所有使用者輸入的編號收集起來，不要邊讀邊刪。
- 先驗證輸入是否合法：是否超範圍、是否重複、是否空輸入。
- 真正刪除時，必須從右往左刪。

#### 核心觀念

例如輸入 2 5 7，應該先刪 7，再刪 5，再刪 2，才不會因為 erase 改變後續索引。

### 2. removeCards 參數型別該怎麼傳

#### 問題

考慮 remove 多張牌時，到底要用陣列、pointer、address 還是其他型別。

#### 結論

最適合的介面是：

```cpp
void removeCards(const std::vector<int>& selectedIndexes);
```

#### 原因

- 使用者一次選的張數不固定，固定大小陣列不適合。
- 只是讀這些索引，不需要修改呼叫端資料，所以用 const reference。
- 不需要 pointer，也不需要額外傳 size。

### 3. vector 的 for 迴圈怎麼寫

#### 問題

不熟 vector 的 for 迴圈，特別是不知道 removeCards 的反向走訪怎麼寫。

#### 討論到的幾種寫法

- 範圍 for：適合單純讀值。
- 索引 for：適合需要控制位置。
- 反向索引 for：適合 removeCards 這種要從右往左處理的情況。

#### 特別釐清的觀念

- `selectedIndexes.end()` 是 iterator，不是整數索引，不能直接拿來當 `int i`。

### 4. sortCards 應該放在哪裡

#### 問題

曾經猶豫 sortCards 是否應該寫在 GameManager。

#### 結論

應該留在 Player。

#### 原因

- cards 是 Player 的 private 資料。
- 排序的是玩家自己的手牌，因此「怎麼排」應該由 Player 負責。
- GameManager 只應該決定什麼時候呼叫 `player.sortCards()`。

### 5. 為什麼 sortCards 是 public 但仍出現不能存取

#### 問題

雖然 sortCards 是 public，但實作時仍出現錯誤。

#### 後續真正定位到的錯誤

實際問題是「非靜態成員參考必須相對於特定物件」，也就是把非靜態成員函式寫成：

```cpp
Player::sortCards();
```

#### 正確觀念

- sortCards 是非靜態成員函式，必須對某個 Player 物件呼叫。
- 正確形式是：

```cpp
player.sortCards();
```

#### 延伸結論

- Card::printCards 不應該負責排序。
- 排序應該先在外面完成，再把牌傳給 printCards 顯示。

### 6. removeCard 錯誤訊息如何顯示牌面

#### 問題

在 Player::removeCard 錯誤訊息中，希望用 Card 類別的 suit 和 rank 顯示是哪張牌。

#### 解法

可以直接使用：

```cpp
Card::rank[cardID / 4]
Card::suit[cardID % 4]
```

#### 原因

- suit 與 rank 是 static const 成員，不需要建立 Card 物件。

### 7. removeCard 的真正檢查點在哪裡

#### 問題

原本 removeCard 內部有用 `hasCard(cards[index - 1])` 這種邏輯。

#### 發現的問題

- `cards[index - 1]` 本來就是從玩家自己的手牌拿出來的。
- 這個檢查沒有真正防到錯誤。

#### 真正應該檢查的內容

- index 是否落在 `1` 到 `cards.size()` 之間。
- 超出範圍應先報錯，而不是拿 hasCard 當主判斷。

### 8. 哪些地方適合加 const / static / static const

#### 問題

想知道目前專案哪些地方適合加 const 或 static 增加安全性。

#### 討論結果

- Card::suit 與 Card::rank 目前寫成 static const，是合理的。
- printCards 如果不依賴物件狀態，可以考慮改成 const 成員函式，或直接做成 static 工具函式。
- 不會改動的區域變數可以加 const，降低誤改風險。
- 會修改物件狀態的函式，例如 addCard、removeCard、removeCards、addScore、sortCards、shuffle，不能加 const。
- 不建議把 Player 的 id、isHuman 硬改成 const 成員，因為後續複製與指派會更麻煩。
- 牌數、梅花 3 的 cardID、每列顯示張數等魔術數字，應提煉成具名常數。

## 三、Rule 模組設計、Hand 結構與牌型判定問題

### 1. Rule 模組應該負責什麼

#### 問題

一開始不清楚整個 rule 模組要怎麼拆。

#### 後來整理出的責任

Rule 模組主要負責三件事：

1. 判斷牌型
2. 比較大小
3. 驗證特殊規則，例如第一手是否符合梅花 3 限制

### 2. struct Hand 是什麼、為什麼可以和 class 一起用

#### 問題

不理解 Hand struct 的意義，也不理解 `Hand Rule::evaluate(...)` 為什麼合法。

#### 討論結果

- Hand 是資料容器，用來打包一手牌的判定結果。
- `Hand Rule::evaluate(...)` 表示：這是 Rule 類別裡的函式，回傳型別是 Hand。
- struct 與 class 本來就可以搭配：
  - Hand 負責描述資料長什麼樣
  - Rule 負責操作這些資料

### 3. 應該寫哪些 Rule 相關函式

#### 當時整理出的核心函式

- evaluate：判斷一手牌的牌型與比較資訊
- beat 或 beats：判斷玩家出的牌是否贏桌面
- isValidFP：第一手是否符合梅花 3 規則
- isStraight
- isFlush 或後來改成 isStraightFlush
- isFullHouse
- isFourOfAKind
- getRanks
- getSuits

### 4. Rule 要不要寫建構子

#### 問題

曾經詢問 Rule 是否需要建構子。

#### 結論

不需要。

#### 原因

- Rule 內部都是 static 函式。
- 不會建立 Rule 物件。
- 若要更嚴格，也可以寫 `Rule() = delete;`。

### 5. header 宣告 static，cpp 還要不要再寫 static

#### 問題

不確定 class 內已經宣告成 static 的函式，在 cpp 定義時還要不要寫 static。

#### 結論

不用，而且不應該再寫。

#### 正確形式

- .h：`static Hand evaluate(...);`
- .cpp：`Hand Rule::evaluate(...) { ... }`

### 6. evaluate 要怎麼處理空桌面

#### 問題

曾經不清楚桌面空牌時 evaluate 該回傳什麼，也不清楚 Hand 裡原本的 isEmpty 該怎麼理解。

#### 討論結果

- played 是空 vector 時，不是一般 INVALID，而是桌面目前沒有牌。
- 空桌面可以額外用 bool isEmpty 表示，也可以用 `EMPTY = -2` 這種特殊 type 表示。

#### 後來收斂出的做法

- 用 `EMPTY` 和 `INVALID` 分開表示兩種不同狀態：
  - EMPTY：桌面沒有牌
  - INVALID：牌型不成立

### 7. beat 與 isValid 要不要寫在一起

#### 問題

曾想把「牌型是否合法」和「是否比桌面大」寫在同一個函式裡。

#### 討論結果

可以，但不建議。

#### 原因

- 桌面清空時，只需要判斷牌型是否合法，不需要比大小。
- 分開後語意比較清楚：
  - evaluate：先判斷牌型
  - beat：再比較是否能壓過桌面

### 8. 用 Hand 本身表示空桌面的設計好不好

#### 問題

曾討論是否可以直接讓 Hand 表示「桌面是空的」，而不是另外維護 tableEmpty。

#### 優點

- 呼叫端邏輯比較簡單。
- 桌面狀態和牌型結果都放在同一種資料型別裡。

#### 缺點

- EMPTY 與 INVALID 的語意必須切清楚，否則容易混淆。
- Hand 的責任會從描述牌型擴張到描述桌面狀態。

#### 結論

對這份作業規模來說是可行的，但從職責純度來看，也可以讓 GameManager 另外維護 tableEmpty。

### 9. 不用比花色的牌型，compareSuit 要怎麼定義

#### 問題

FULLHOUSE 和 FOUROFAKIND 不需要比花色，不確定 compareSuit 應該填什麼。

#### 討論結果

- compareSuit 可以填 -1、EMPTY 或其他佔位值。
- 但更重要的是，beat 必須根據牌型決定是否要比花色。

#### 特別提醒

- FULLHOUSE 與 FOUROFAKIND 應該只比 compareRank。
- 不應該依賴 compareSuit 去決定勝負。

### 10. EMPTY 當 compareSuit 佔位值會不會有問題

#### 問題

曾經把 compareSuit 也設成 EMPTY，想確認這樣是否安全。

#### 結論

- 程式不一定馬上壞，但語意上容易混淆。
- EMPTY 原本代表桌面沒牌，不應讓它同時又代表「這個牌型不比花色」而產生雙重語意。

### 11. isPair 要不要獨立做 helper

#### 問題

曾猶豫一對是否也要像五張牌型一樣拆成 helper。

#### 討論結果

- 可以寫，但不一定必要。
- 一對邏輯很短，如果直接在 evaluate 處理也合理。
- 比較值得拆的是順子、葫蘆、鐵支、同花順這類較複雜的牌型。

### 12. 為什麼需要 private helper function

#### 問題

曾經不理解為什麼要把牌型判斷拆成 private helper。

#### 討論結果

- 這是為了避免 evaluate 變成一個過長、過雜的巨型函式。
- private helper 的作用是把複雜邏輯拆成可單獨理解與除錯的小單元。

### 13. isStraight 怎麼寫

#### 問題

順子的判定邏輯特別容易卡住，因為要同時處理：

- 一般順子
- A2345 合法
- 10JQKA 合法
- JQKA2 不合法

#### 後來整理出的判斷思路

- 先把 ranks 取出並排序。
- 先檢查是否有重複點數。
- 特判 A2345。
- 排除 JQKA2。
- 其餘情況再用 `ranks[4] - ranks[0] == 4` 判斷一般順子。

### 14. isStraight 是否要先檢查長度

#### 問題

曾特別問順子 helper 是否需要先檢查 `cards.size()`。

#### 結論

要。

#### 原因

- 順子在這份作業中只對 5 張牌有意義。
- 其他五張牌型 helper，例如 isFullHouse、isFourOfAKind、isFlush，也都應該先檢查長度。

### 15. isStraight 實作檢查時發現的隱藏 bug

#### 問題

在貼出 isStraight 與 getRanks/getSuits 的實作後，發現 helper 本身外還有更根本的 bug。

#### 發現的 bug

原本寫法類似：

```cpp
vector<int> ranks;
ranks[i] = cards[i] / 4;
```

這是越界存取，因為 ranks 一開始是空 vector。

#### 正確作法

應改成：

```cpp
ranks.push_back(cards[i] / 4);
```

getSuits 也有一樣的問題。

### 16. 越界存取是什麼

#### 問題

之後又特別要求詳細解釋越界存取。

#### 解釋重點

- `vector<int> ranks;` 的 size 是 0。
- `ranks[0] = 5;` 會去寫一個不存在的位置。
- `operator[]` 不做邊界檢查，因此雖然編譯不會報錯，但執行時屬於未定義行為。

#### 可能結果

- 程式 crash
- 程式沒 crash 但資料錯誤
- 這次沒事，下次才壞

### 17. isFlush 不想用 flag，有沒有更乾淨的寫法

#### 問題

曾詢問 isFlush 是否可以不建立 flag。

#### 討論結果

可以，直接在迴圈內遇到不同花色就 return false，全部檢查完後 return true。

#### 額外釐清

- isFlush 不應該先依賴 isStraight。
- 是否同花和是否順子是兩件不同事情。
- 同花順應該在 evaluate 內用 `isFlush && isStraight` 組合判斷。

### 18. full house 怎麼判斷

#### 問題

曾經卡在葫蘆要如何判斷。

#### 後來整理出的思路

- 先檢查長度是否為 5。
- 取 ranks 並排序。
- 合法型態只有兩種：
  - AAABB
  - AABBB
- 可用兩個 case 分開判斷，最後回傳 `case1 || case2`。

### 19. C++ 比較運算陷阱：`a == b == c`

#### 問題

在寫 FULLHOUSE 或 FOUROFAKIND 時，曾經用過類似 `ranks[0] == ranks[1] == ranks[2]` 的寫法。

#### 討論結果

- 這在 C++ 裡是錯的。
- 因為會先算 `(a == b)`，得到布林值，再拿布林值去跟 c 比較。
- 正確寫法必須拆成：

```cpp
a == b && b == c
```

### 20. rank 和 suit 要不要綁在一起

#### 問題

曾經發現如果把 ranks 和 suits 分開排序，兩者就不再對應同一張牌。

#### 討論結果

- 可以用 `vector<pair<int,int>>`、自訂 struct，或乾脆直接保留 cardID。
- 若目的是在排序後仍保留 rank 與 suit 的對應關係，`pair<int,int>` 最方便。

### 21. straight 最大牌的花色怎麼找

#### 問題

這個問題的根源就是 rank 和 suit 排序後失去對應。

#### 解法

- 先把 rank 和 suit 綁成 pair 再 sort。
- 排序後看最後一張 pair，就能同時得到最大牌的 rank 與 suit。

### 22. sort(pair) 為什麼會先按照 rank 排

#### 問題

曾特別問 `sort(rankSuit.begin(), rankSuit.end())` 為什麼會先照 rank 排。

#### 結論

- 因為 C++ 對 pair 預設使用字典序比較。
- 先比 `.first`，相同再比 `.second`。

### 23. beat function 大概要怎麼寫

#### 問題

曾經希望先拿到一個大方向，知道 beat 整體判斷流程。

#### 後來整理出的核心邏輯

- 先檢查玩家出的牌是否合法。
- 若 table.type == EMPTY，任何合法牌都可以出。
- 若 player.type 與 table.type 不同：
  - 只有五張牌型之間可以互壓
  - 以 type 大小判斷勝負
- 若 player.type 與 table.type 相同：
  - 先比 compareRank
  - compareRank 相同再比 compareSuit
- FULLHOUSE 與 FOUROFAKIND 只比 compareRank。

### 24. g++ rule.cpp 為什麼出現 `_main` 錯誤

#### 問題

曾經直接編譯 rule.cpp，結果出現 linker 找不到 `_main`。

#### 討論結果

- `g++ rule.cpp` 不只是編譯，也會嘗試連結成可執行檔。
- 但 rule.cpp 本身沒有 main，因此 linker 會報錯。

#### 延伸解法

- 如果只是想檢查單檔有沒有語法或型別錯誤，應使用：

```cpp
g++ -c rule.cpp
```

### 25. CMakeLists.txt 基本怎麼寫

#### 問題

後來曾經問過最基本的 CMakeLists.txt 要怎麼寫。

#### 當時整理出的方向

- 設定 cmake 最低版本
- 設定 project 名稱
- 設定 C++ 標準
- 在 add_executable 中列出 main.cpp、card.cpp、player.cpp、bot.cpp、rule.cpp、gameManager.cpp 等來源檔

## 四、GameManager、流程控制與責任切分問題

### 1. pass 邏輯該寫在哪裡

#### 問題

曾經直接問玩家 pass 的邏輯應該寫在哪個類別。

#### 結論

應該寫在 GameManager。

#### 原因

- pass 是回合流程控制，不是牌型規則。
- GameManager 才知道輪到誰、已有幾人 pass、是否該清桌。

### 2. 玩家打出的牌紀錄該放哪裡

#### 問題

曾經不確定玩家打出的牌與桌面牌該放在 Player、Rule 還是其他地方。

#### 結論

應該放在 GameManager。

#### 建議資料

- tableCards：桌面實際牌
- tableHand：桌面牌型資訊
- lastPlayerId 或等價狀態：上一手有效出牌者

### 3. 一開始如何決定 GameManager 的責任邊界

#### 問題

使用者曾要求先看完 oop/hw2 所有檔案，再列出 GameManager 應該做什麼。

#### 當時整理出的責任

- 接收玩家資料與遊戲次數
- 洗牌、發牌
- 找出持有梅花 3 的先手
- 控制輪流出牌、pass、清桌
- 調度合法性檢查
- 紀錄玩家出完牌順序
- 計分與最終排名

#### 同時確認的原則

- 不要在 GameManager 重寫 Rule 的規則判定
- 不要在 GameManager 重寫 Player 的手牌操作
- 不要在 GameManager 重寫 Card 的印牌與洗牌邏輯

### 4. totalGames 一開始曾被誤解成回合數

#### 問題

在設計 GameManager function 時，曾經把使用者輸入的 totalGames 理解成單局中的回合數。

#### 後來修正

- totalGames 指的是要玩幾場完整遊戲。
- 單場遊戲要一直玩到所有玩家都出完牌才結束。
- 因此外層應是「總共幾場遊戲」，不是「幾個回合」。

### 5. currentGame 與 currentRound 的定義後來重新釐清

#### 當時釐清的內容

- totalGames：總共要玩幾場完整遊戲
- currentGame：現在是第幾場完整遊戲
- currentRound：某一場遊戲裡，第幾圈出牌流程

#### 特別修正的地方

- currentRound 不應該每有人出一手牌就加一。
- 應該在所有仍在局內的玩家都完成一次動作後，才算一個 round。

### 6. 曾經有一段時間使用者只想自己練習，不希望直接改檔

#### 問題

中途曾有一段時間直接修改 header，後來使用者明確表示：

- 想自己練習
- 希望只分析、列清單，不要直接幫忙改檔

#### 後續配合方式

- 不再直接代寫 header
- 改成只整理該寫的 function、member 與責任切分

### 7. main.cpp 和 GameManager 誰負責建立玩家

#### 問題

main.cpp 原本已經在讀完 totalPlayer 與 totalGame 後建立 `vector<Player>`，但後續又討論過兩種不同的 GameManager 建構方式。

#### 發現的風險

- 如果 main.cpp 建一次玩家，GameManager 又自己建一次，責任就重疊了。

#### 後來整理出的原則

- 玩家建立責任必須二選一。
- 若 main.cpp 建玩家，就把 `vector<Player>` 傳給 GameManager。
- 若 GameManager 建玩家，main.cpp 就不應再先建立一份。

### 8. Player 裡雖然有 passState，但 GameManager 不一定能直接用

#### 問題

曾發現 Player 類別裡已有 passState 成員，但它是 private，且沒有公開 getter/setter。

#### 引出的設計選擇

- 方案一：在 Player 補 `setPass()`、`isPassed()`。
- 方案二：不改 Player，讓 GameManager 自己維護 `vector<bool> passState`。

### 9. 是否需要另外保存 tableCards

#### 問題

曾經只打算保留 tableHand，但後來被指出這樣根本無法印出桌面實際有哪些牌。

#### 結論

必須同時有兩份資料：

- tableCards：顯示用，保存桌面上的 cardID
- tableHand：比較用，保存 evaluate 後的牌型資訊

#### 這個問題的重要性

- 它明確區分了「比較資料」和「顯示資料」不能混為一談。

### 10. 合法出牌流程應怎麼走

#### 後來整理出的基本流程

1. 玩家輸入一組牌，整理成 cardID 的 vector
2. 若桌面不空，先檢查張數是否與桌面相同
3. 用 `Rule::evaluate(playedCards)` 判斷牌型是否合法
4. 若結果是 INVALID，代表不能出
5. 若桌面不空，再用 `Rule::beat(playedHand, tableHand)` 比較大小
6. 若是整場遊戲第一手，再用 `Rule::isValidFP(playedCards)` 驗證是否符合梅花 3 規則

### 11. 如何接收人類玩家輸入

#### 問題

曾經討論人類玩家輸入一整行牌編號或 pass 時應怎麼讀。

#### 後來整理出的方式

- 用 getline 讀整行
- 若整行是 pass，回傳空 vector
- 若不是 pass，就用 istringstream 把每個索引拆出來

#### 對應函式構想

- getHumanPlay(const Player& player)

### 12. Player 的 cards 要不要改成 public

#### 問題

因為 GameManager 需要讀玩家手牌、顯示手牌、把輸入 index 轉成 cardID，看起來似乎把 cards 改成 public 會比較方便。

#### 結論

不建議。

#### 原因

- 若 cards 變 public，任何地方都能直接 push_back、erase、clear，很容易破壞封裝。

#### 較好的做法

- 提供 getter，例如 `getCard(int index)`、`getCards() const`、`getIsHuman() const`。

### 13. cardID 與 hand index 要不要統一

#### 問題

曾經特別整理過資料格式應如何流動。

#### 後來收斂出的原則

- 輸入層使用 hand index
- 內部邏輯一律轉成 cardID

#### 對應到流程

- getHumanPlay：回傳手牌 index
- getBotPlay：最好也回傳同樣格式
- takeTurn：在這裡把 index 轉成 cardID
- Rule::evaluate、applyPlay、printTable 全部用 cardID

### 14. getBotPlay 該回傳什麼格式

#### 問題

曾經發現註解裡人類流程寫 cardIndex，Bot 流程卻寫 cardID，造成介面不一致。

#### 結論

- 人類與 Bot 最好回傳同一種格式，不要一個回 index、一個回 cardID。

### 15. lastPlayedPlayerID 一定要存嗎

#### 問題

曾經考慮全員 pass 之後是不是一定要額外記錄最後有效出牌者。

#### 後來整理出的觀念

- 若每次成功出牌後都把 passState 全部重設為 false
- 每次有人 pass 只把該玩家標成 true
- 那 shouldClearTable 成立時，唯一仍是 false 的玩家就是最後有效出牌者

#### 結論

- 若 passState 的語意維持清楚，就不一定需要額外存 lastPlayedPlayerID。

### 16. GameManager 還缺哪些 function

#### 後來整理出的缺口

- takeTurn(int playerID)
- handlePass(int playerID)
- assignGameScores()
- isLegalPlay(const vector<int>& played)
- applyPlay(int playerID, const vector<int>& played)
- findStartPlayer()
- clearTable()
- printRoundInfo()
- printRoundScore()
- printFinalRank()

#### 也提過的命名問題

- public 若有 start()，private 又有 startGame()，名稱太接近容易混淆。

### 17. takeTurn 是不是一定要有

#### 問題

曾經問過 takeTurn 是否是必須函式。

#### 結論

不是必要，但有助於模組化。

#### 說明

- 也可以把所有行為都直接寫進 startGame()。
- takeTurn 只是把「輪到一位玩家時發生的整包事情」抽出來，讓主流程更容易讀。

### 18. 建構子裡的初始化時機出現過錯誤

#### 曾發現的問題

- 有版本把 `currentGame = startingPlayerID`，其實應該是 `currentPlayerID = startingPlayerID`。
- 也曾在建構子裡就呼叫 findStartPlayer()，但那時還沒發牌，根本找不到誰有梅花 3。

#### 正確時機

- 先洗牌
- 再發牌
- 發完牌後才找先手
- 然後把 currentPlayerID 設成 startingPlayerID

### 19. 三人局發牌邏輯怎麼處理

#### 題目要求

三人局 52 張牌無法平均分配，會多 1 張，且要發給持有梅花 3 的玩家。

#### 後來整理出的做法

- 每位玩家先拿 17 張
- 剩下 1 張
- 先找誰拿到梅花 3
- 再把最後一張補給那位玩家
- 最後所有玩家 sortCards()

### 20. 三人局的 edge case：最後一張剛好是梅花 3

#### 問題

若最後一張剛好是梅花 3，那前 51 張平均發完後，沒有人會持有梅花 3，規則就無法成立。

#### 後來整理出的保護性處理

- 若 `totalPlayers == 3` 且 `deck.card[51] == 0`
- 則先把 `deck.card[51]` 與 `deck.card[0]` 交換

#### 後續 review 時的評估

- 這段寫法雖然硬，但因為牌堆 cardID 唯一，並不會造成梅花 3 消失或重複。
- 因此後來把它歸類成「寫法不漂亮，但不是立即 bug」。

### 21. findStartPlayer 的細節補強

#### 問題

找到持有梅花 3 的玩家後，如果不 break，雖然理論上不會找到第二個，但結構上仍不夠乾淨。

#### 解法

- 一旦找到，就立刻設定 startingPlayerID 與 currentPlayerID，然後 break。

### 22. deck 的宣告方式也曾造成誤解

#### 問題

曾經出現 `Card deck();` 這種寫法。

#### 真正含義

- 這是函式宣告，不是成員變數。

#### 正確寫法

- 應該寫成：

```cpp
Card deck;
```

### 23. GameManager 流程後來曾被整理成完整流程圖

#### 當時整理出的流程重點

- start -> 外層 loop 跑 totalGames 場
- 每場開始時：shuffle、dealCards、findStartPlayer
- 再進入玩家輪流 takeTurn
- 人類用 getHumanPlay，Bot 用 getBotPlay
- pass 時更新 passState，必要時 clearTable
- 成功出牌時更新 table、tableHand、passState
- 玩家出完牌則加入 roundRank
- 單場結束後 assignGameScores 與 printRoundScore
- 所有場次結束後 printFinalRank

## 五、順子 / 同花順特判、review 與交作業前整理

### 1. 後期曾特別修正 A2345 的比較邏輯

#### 使用者需求

曾明確要求修正順子與同花順的規則，要求包括：

- A2345 要是最小順子
- 10JQKA 合法
- JQKA2 不合法
- 比較大小時要依順子中的最大牌決定
- 最大牌相同時再比該牌花色

#### 當時真正定位到的 bug

- 問題不在 isStraight 的合法性判斷本身
- 真正錯的是 evaluate 裡對 compareRank / compareSuit 的設定

#### 修正方向

- 保留原本 isStraight 主體
- 在 evaluate 針對 A2345 特判
- STRAIGHTFLUSH：A2345 時 compareRank 改取 5 的 rank
- STRAIGHT：A2345 時 compareRank / compareSuit 改取 5 那張牌

### 2. 後期曾做過一次 review

#### 當時找到的問題

- printTable() 缺少上一手出牌玩家資訊
- printRoundInfo() 缺少本輪出牌順序
- 三人發牌時 swap 寫法看起來硬，但不是立即 bug

#### 當時也確認正確的項目

- A2345 compareRank / compareSuit 修正成立
- JQKA2 仍然不合法
- 第一手不能 pass 的邏輯成立
- 4、3、2、1 分計分成立
- 三人局多出的一張會發給持有梅花 3 的玩家

### 3. 使用者後來只要求修 printTable

#### 實際修改內容

- 原本 printTable 只輸出桌面牌型
- 修改後，在桌面非空時會顯示上一手出牌玩家

#### 對應到的規則

- 每次出牌時需顯示桌面牌型與上一手出牌玩家

#### 明確未改項目

- printRoundInfo 缺少本輪出牌順序這件事有被發現，但當時使用者只要求修 printTable，因此沒有往下改。

### 4. 準備交作業時，report.md 原本是空的

#### 問題

之後使用者表示要交作業，要求整理：

- 程式中的大老二規則
- 每個檔案的分工
- 所有 function 的功能與原理

#### 當時發現的情況

- report.md 存在，但內容是空白的。

#### 後來補上的內容

- 程式目標
- 卡牌表示方式
- 大老二規則在程式中的實作方式
- 各檔案分工
- 各檔案所有 function 的功能與原理
- 整體設計原理總結與結論

#### 當時特別寫進報告的規則

- A2345 視為最小順子
- 10JQKA 合法
- JQKA2 不合法
- 同花順比較依順子最大牌
- 五張牌型大小為 Straight < Full House < Four of a Kind < Straight Flush
- 第一手需符合梅花 3 規則

## 六、這次 session 中實際出現過的所有問題總表

以下把本次對話中實際出現過的問題完整列出：

1. 要先看完 oop/hw2 所有檔案，再列出下一步該做什麼。
2. remove 多張卡時，如何避免刪除後索引位移。
3. removeCards 參數應該用 vector、pointer、陣列還是 reference。
4. 哪些地方適合加 const / static / static const。
5. vector 的 for 迴圈怎麼寫。
6. sortCards 放在 Player 還是 GameManager 比較合理。
7. 為什麼 sortCards 是 public 卻顯示不能存取。
8. 如何用 Card::suit 和 Card::rank 顯示錯誤牌面。
9. removeCard 真正應該檢查的是什麼。
10. Rule 模組整體應該怎麼設計。
11. Rule 相關語法骨架該怎麼寫。
12. 需要寫哪些 Rule 函式，以及每個函式做什麼。
13. struct Hand 是什麼，為什麼可以和 class 合用。
14. 玩家 pass 的邏輯應寫在哪裡。
15. Rule 要不要建構子。
16. 玩家打出的牌與桌面牌該放哪裡。
17. isPair 要不要獨立成 helper。
18. beat 和 isValid 能不能寫在一起。
19. 是否可用 Hand 或 EMPTY 表示空桌面。
20. 這種設計好不好，語意是否會混淆。
21. rule.h 初版還缺什麼、有哪些拼字與介面問題。
22. header 裡宣告 static，cpp 定義時還要不要再寫 static。
23. isStraight 怎麼處理一般順子、A2345、10JQKA、JQKA2。
24. getRanks / getSuits 為什麼會越界。
25. 越界存取到底是什麼。
26. isStraight 是否要先檢查長度。
27. isFlush 能不能不用 flag。
28. 為什麼需要 private helper function。
29. full house 應如何判斷。
30. evaluate 應如何處理空桌面與比較欄位。
31. FULLHOUSE / FOUROFAKIND 不比花色時 compareSuit 怎麼定義。
32. EMPTY 當 compareSuit 佔位值會不會有語意風險。
33. `a == b == c` 為什麼是 C++ 陷阱。
34. rank 和 suit 是否應綁成 pair / struct。
35. straight 的最大牌花色怎麼找。
36. 已有 ranks、suits 時能不能再配成 pair。
37. sort(pair) 為什麼會先按 rank 排。
38. beat function 的整體架構。
39. `g++ rule.cpp` 為什麼會報 `_main` 找不到。
40. 若只想檢查單檔能否編譯，該怎麼下指令。
41. CMakeLists.txt 基本該怎麼寫。
42. GameManager 應負責哪些成員與函式。
43. totalGames、currentGame、currentRound 的語意應怎麼區分。
44. 使用者想自己練習時，如何改成只分析不代寫。
45. main.cpp 與 GameManager 誰該負責建立玩家。
46. Player 的 passState 是否該由 GameManager 接手管理。
47. 為什麼不能只有 tableHand，還需要 tableCards。
48. 人類玩家輸入要怎麼讀。
49. Player 的 cards 要不要改成 public。
50. hand index 與 cardID 應如何流動與統一。
51. getBotPlay 應該回傳什麼格式。
52. lastPlayedPlayerID 是否一定要存。
53. GameManager 還缺哪些 function。
54. takeTurn 是否為必要函式。
55. GameManager 建構子內初始化時機錯在哪裡。
56. 三人局發牌邏輯該怎麼寫。
57. 如果最後一張剛好是梅花 3，該怎麼保護規則。
58. findStartPlayer 找到後是否應該 break。
59. deck 應該如何正確宣告為成員變數。
60. A2345 在順子與同花順中的 compareRank / compareSuit 錯在哪裡。
61. review 後發現 printTable 缺少上一手玩家、printRoundInfo 缺少本輪順序。
62. 三人局 swap 寫法看起來有風險，但是否真的是 bug。
63. 準備交作業時，report.md 為空，需補完整文件。
64. 最後需要把整個 session 內容整理到 logs.md，且不能漏掉小問題。

## 七、本次 session 中實際修改過的內容

### 1. rule.cpp

曾實際修改過：

- A2345 在 STRAIGHT 中的 compareRank / compareSuit
- A2345 在 STRAIGHTFLUSH 中的 compareRank

### 2. gameManager.cpp

曾實際修改過：

- printTable，使其在桌面非空時顯示上一手出牌玩家

### 3. report.md

曾實際修改過：

- 從空白狀態補成可交作業的完整報告

### 4. logs.md

本次最後整理並重寫：

- 把整個 session 中所有與 oop/hw2 有關的對話整理進來
- 刪除重複版本與重複段落

## 八、本次 session 中明確討論過但沒有實際修改的項目

以下項目在對話中有被指出或分析，但最後沒有在當下直接修改：

- printRoundInfo 缺少本輪出牌順序
- 三人局 swap 寫法不夠漂亮，但評估後不算立即 bug
- takeTurn 是否抽成函式，最後停留在設計討論層級
- lastPlayedPlayerID 是否要保留，最後停留在設計取捨層級
- Player 的 passState 是否外移給 GameManager，最後屬於設計選擇

## 九、可直接發展成心得的重點

### 1. 先切責任，再補函式

這次最大的學習不是先寫牌型判定，而是先把 Card、Player、Rule、GameManager 的責任拆清楚。若沒有先切責任，GameManager 很容易重寫已經存在的邏輯。

### 2. 合法性判斷與比較邏輯要分開看

A2345 的問題非常典型：牌型是否合法可能已經判對，但 compareRank / compareSuit 還是可能錯。除錯時不能只看判斷函式本身，還要追後續資料怎麼被使用。

### 3. 比較資料與顯示資料不能混為一談

只存 tableHand 雖然能比大小，但根本印不出桌面。這次一個重要修正就是明確區分 tableCards 與 tableHand。

### 4. 小語法陷阱會直接影響規則正確性

像是：

- 非靜態成員函式不能用類別名直接呼叫
- `a == b == c` 不是數學連等
- vector 空的時候不能直接用 `v[i] = ...`

這些表面上像是小語法問題，但都會直接讓牌型判斷或流程控制錯掉。

### 5. review 不只是在找 crash，也是在對照作業規格

printTable 少了上一手玩家、printRoundInfo 少了本輪順序，這些不一定會讓程式壞掉，但仍然是作業規格要求的一部分。

### 6. 做報告前要重新通讀整體架構

report.md 原本是空的，後來必須重新讀 main、Card、Player、Rule、Bot、GameManager，才能把規則、分工與所有 function 整理完整。這也說明作業報告不能只憑印象寫。

## 十、session 結論

這次 oop/hw2 對話 session 主要完成了幾件事：

1. 先從專案盤點與責任切分開始，逐步建立 Player、Rule、GameManager 的分工。
2. 釐清了 removeCards、const/static、vector 走訪、非靜態成員呼叫等多個 C++ 基礎問題。
3. 建立 Rule 模組的核心設計，並釐清 EMPTY、INVALID、Hand、beat、evaluate、順子與葫蘆等細節。
4. 逐步整理出 GameManager 的資料結構、流程、三人發牌特殊規則與整體遊戲控制方式。
5. 後期針對 A2345 的順子 / 同花順比較邏輯做了修正，並 review 顯示層面的缺漏。
6. 補齊 report.md 的交作業文件，最後再把整個 session 歷程整理成這份 logs.md。

這份 logs 可以直接作為後續撰寫心得、回顧除錯過程、整理設計決策與說明實作脈絡的基礎資料。# oop/hw2 大老二作業 session 紀錄

整理目的：完整保留本次對話 session 中，所有和 oop/hw2 作業有關的需求、疑問、卡點、設計修正、語法陷阱、編譯問題與對應解法，作為後續撰寫心得與回顧實作過程的素材。

## 1. 互動方式的調整

- 對話前半段以讀檔、盤點缺口、檢查設計與補功能方向為主。
- 對話後半段，使用者明確表示不要再直接改檔，想要自己手寫，因此後續改成只提供設計說明、判斷邏輯、語法骨架與錯誤原因。
- 這個轉變本身也是實作過程的一部分：從直接補程式，改成把規則與資料結構釐清，讓使用者自己落實。

## 2. 專案初始盤點與整體缺口

### 一開始看到的狀態

- main.cpp 只負責讀取玩家人數與遊戲次數，尚未啟動完整遊戲流程。
- gameManager.cpp 與 gameManeger.h 一開始是空的。
- aiplayer.cpp 與 aiplayer.h 一開始是空的。
- bot.cpp 與 bot.h 也曾是空的。
- rule 模組在早期狀態下尚未完整成形。
- player 類別已有基本欄位與部分手牌操作。
- card 類別已完成牌面資料、shuffle() 與 printCards()。

### 當時先確認出的主要缺口

- Player 需要把基本資料、刪牌、排序等介面先穩定下來。
- Rule 模組需要負責牌型判定、比較大小、首出規則驗證。
- GameManager 需要負責整個遊戲流程、桌面狀態、pass、回合、計分、排名。
- 人類玩家輸入與手牌索引顯示要明確。
- AI 應該放到最後再補。

### 額外觀察到的問題

- 當時曾編譯到 Player 建構子沒有正確把 id 和 isHuman 存進成員。
- 私有欄位 isHuman 曾出現未被使用的警告。

## 3. 玩家建立責任與 main.cpp / GameManager 的分工

### 出現的設計分歧

- main.cpp 已經在讀完 totalPlayer 與 totalGame 之後建立了 vector<Player> players。
- 但後來又討論過另一種寫法，讓 GameManager 自己依 totalPlayers 建玩家。

### 最後釐清的結論

- 玩家建立責任只能二選一，不能 main.cpp 建一次、GameManager 又建一次。
- 如果 main.cpp 已經建好 players，就把 players 傳進 GameManager。
- 如果 GameManager 決定自己建玩家，main.cpp 就不應再先建立 vector<Player>。

## 4. remove 多張牌的設計

### 問題

- 使用者想實作一次刪除多張手牌。
- 輸入方式是使用者看到手牌後，輸入從左到右的牌編號。

### 卡點

- 如果邊讀邊刪，前面元素被 erase 後，後面的索引會往前移，容易刪錯牌。

### 討論後的解法

- 先收集所有輸入的編號，不要邊讀邊刪。
- 先驗證輸入是否合法：
- 是否空輸入。
- 是否超出手牌範圍。
- 是否有重複索引。
- 真正刪除時要從右往左刪。

### 核心觀念

- 例如輸入 2、5、7，正確順序應先刪 7，再刪 5，再刪 2。

## 5. removeCards 的參數型別與 vector for 迴圈

### 問題

- 使用者不確定 removeCards 該傳陣列、pointer、address 還是其他型別。
- 也不熟 vector 的 for 迴圈寫法，尤其是反向刪除時的索引控制。

### 當時整理出的結論

- removeCards 最適合的介面是：
- void removeCards(const std::vector<int>& selectedIndexes);
- 用 const reference 的理由是：張數不固定、只讀不改、也不需要手動傳 size。

### 迴圈的討論重點

- 範圍 for 適合單純讀資料。
- 索引 for 適合需要用 index 控制流程時。
- 反向索引 for 適合 removeCards 這種 erase 會影響索引的情況。
- selectedIndexes.end() 是 iterator，不是整數索引，不能直接拿來當 int 用。

## 6. Player 模組中的其他細節問題

### sortCards 應該放在哪裡

- 曾思考過 sortCards 是否應該寫在 GameManager。
- 最後結論是應留在 Player，因為 cards 是 Player 的 private 資料。
- GameManager 只決定什麼時候叫玩家排序，不應接管排序細節。

### sortCards 為什麼顯示不能存取

- 實際錯誤是把 sortCards 寫成 Player::sortCards()。
- 這是非靜態成員函式，必須綁定某個具體 Player 物件。
- 正確呼叫形式應該是 player.sortCards()。

### Card::printCards 的責任

- 討論後確認 printCards 不應該負責排序。
- 正確做法是先在外部排好牌，再把資料交給 printCards 顯示。

### removeCard 錯誤訊息顯示牌面

- 錯誤訊息若要顯示是哪張牌，可以直接用：
- Card::rank[cardID / 4]
- Card::suit[cardID % 4]
- 原因是 suit 和 rank 是 static const 成員，不需要建立 Card 物件。

### removeCard 的更大問題

- 曾經用 hasCard(cards[index - 1]) 來檢查是否擁有這張牌，但邏輯有誤。
- 因為 cards[index - 1] 本來就取自玩家自己的手牌。
- 真正應該先檢查的是 index 是否落在 1 到 cards.size() 範圍內。

### Player 後續確認過的修正方向

- 建構子應用 initializer list 初始化 score、id、isHuman。
- removeCard 先驗證 index 範圍再 erase。
- removeCards 反向刪除的方向是正確的。
- sortCards 留在 Player 內部是合理設計。

## 7. const / static / static const 的使用時機

### 討論內容

- Card::suit 和 Card::rank 已經是 static const，這個設計是對的。
- 區域變數若不會改動，可以加 const 減少誤改。
- addCard、removeCard、removeCards、addScore、sortCards、shuffle 這些會改動狀態的函式不能加 const。
- 不建議為了安全就把 Player 的 id、isHuman 直接改成 const 成員，因為後續複製與指派會比較麻煩。
- 牌數、每列顯示張數、梅花 3 的 card id 等魔術數字，適合提煉成具名常數。

## 8. GameManager 的整體責任

### 根據作業需求整理出的主要職責

- 接收玩家資料與遊戲次數。
- 洗牌與發牌。
- 找出持有梅花 3 的先手。
- 控制玩家輪流出牌與 pass。
- 驗證第一手與後續出牌是否合法。
- 在所有其他人都 pass 時清空桌面。
- 記錄玩家出完牌的順序。
- 依名次加分。
- 每局結束後顯示目前積分。
- 所有遊戲結束後做最終排名。

### 從完整題目要求中進一步釐清的規則

- 玩家數只能 2 到 4 人。
- 玩家 1 是人類，其餘是電腦。
- 3 人局會多 1 張牌，要給持有梅花 3 的玩家。
- 點數大小順序為 3 到 2。
- 花色順序為梅花、方塊、紅心、黑桃。
- 支援牌型為單張、一對、順子、葫蘆、鐵支、同花順。
- 不包含同花與三條。
- 第一手不可 pass。
- 第一手若出單張必須是梅花 3。
- 第一手若出一對或五張牌型必須包含梅花 3。
- 出牌必須和桌面張數相同且更大。
- 所有其他人都 pass 時，桌面清空，由最後有效出牌者自由出新牌型。

## 9. totalGames、currentGame、currentRound 的定義

### 重要概念修正

- 曾經一度把使用者輸入的 totalGames 理解成回合數或輪數。
- 後來明確更正：輸入的是要玩幾次完整遊戲，不是單局中的出牌輪數。

### 修正後的理解

- 一次完整遊戲要玩到所有玩家都出完牌為止。
- currentGame 代表第幾場完整遊戲。
- currentRound 代表單場遊戲中第幾輪輪流出牌的循環，不是每出一手牌就加一。
- currentRound 應該在所有還在局內的玩家都完成一次行動後才加一。

### 相關命名討論

- public 用 start() 當整個程式入口比較合適。
- private 可以用 startGame() 或 runSingleGame() 表示單場遊戲。
- start 和 startGame 太接近時容易混淆。

## 10. GameManager 需要哪些函式

### 當時整理出還缺的重要函式

- takeTurn(int playerID)：一位玩家完整的一次行動流程。
- handlePass(int playerID)：處理 passState 與是否清桌。
- assignGameScores()：依 finishOrder 或 roundRank 給 4、3、2、1 分。
- isLegalPlay(const vector<int>& played)。
- applyPlay(int playerID, const vector<int>& played)。
- findStartPlayer()。
- clearTable()。
- printRoundInfo()。
- printRoundScore()。
- printFinalRank()。

### 對 takeTurn 的結論

- takeTurn 不是作業規定的必要函式。
- 可以先把邏輯全部寫在 startGame() 的 while 迴圈裡。
- 但 takeTurn 可以讓主流程更短、更容易閱讀與重構。

## 11. GameManager 的狀態設計

### pass 邏輯應該放哪裡

- pass 是回合流程控制，不是牌型規則，所以應該寫在 GameManager。
- Rule 只負責判斷牌是否合法與大小。
- Player 只代表單一玩家，不負責整場流程。

### 桌面資料要怎麼存

- 後來明確指出只有 Hand tableHand 不夠，因為 Hand 只能表示牌型與比較資訊，不能還原桌面實際有哪些牌。
- 因此需要同時保留：
- tableCards：桌面實際 cardID。
- tableHand：桌面牌型與比較資訊。

### 玩家出牌時的資料表示法

- 本次玩家打出的牌用 vector<int> playedCards 表示，內容是 cardID。
- 桌面比較資訊用 Hand tableHand 表示。

### applyPlay 或 updateTable 的責任

- 將玩家出的牌寫入 tableCards。
- 對 tableCards 做 evaluate，更新 tableHand。
- 從玩家手牌中 removeCards()。
- 重設 passState。
- 視需要更新 lastPlayerIndex 或最後有效出牌者資訊。

### lastPlayedPlayerID 要不要另外存

- 一開始曾提議增加 lastPlayedPlayerID。
- 後來重新思考後發現，如果 passState 的語意維持一致，其實可以不一定需要。
- 做法是：每次有人成功出牌時，passState 全部重設為 false；之後每次有人 pass，只把那位玩家標成 true。
- 這樣當 shouldClearTable() 成立時，唯一仍為 false 的人就是最後有效出牌者。

### 其他狀態的分工

- startingPlayerID 是這一場的起始先手。
- currentPlayerID 是目前輪到誰。
- 新的一場開始時，currentPlayerID 應先設成 startingPlayerID。
- deck 的正確成員宣告是 Card deck;，不是 Card deck();。

## 12. GameManager 建構子與先手初始化問題

### 當時發現的錯誤

- 曾經出現 currentGame = 1、currentRound = 1、startingPlayerID = findStartPlayer() 之後，又把 currentGame = startingPlayerID 的邏輯。
- 這其實是把 currentGame 錯誤覆蓋掉，正確應該是 currentPlayerID = startingPlayerID。

### 更大的時機問題

- 建構子執行時還沒發牌，所以所有玩家手上都沒有牌。
- 這時呼叫 findStartPlayer() 找不到任何持有梅花 3 的玩家。

### 正確時機

- 先洗牌。
- 再 dealCards。
- 發完牌後才呼叫 findStartPlayer()。
- 然後設定 startingPlayerID 與 currentPlayerID。

## 13. 三人局發牌與先手的特殊規則

### 三人局的基本處理

- 52 張牌不能平均分。
- 先算 base = 52 / totalPlayers。
- 三人局時每人先發 17 張。
- 最後剩下 1 張。
- 這張多出的牌要補給持有梅花 3 的玩家。

### edge case：最後一張剛好是梅花 3

- 如果 deck.card[51] 剛好是梅花 3，那前 51 張平均發完後，沒有人會先持有梅花 3。
- 這樣就會導致 hasClub3() 找不到人，也就無法決定最後一張要補給誰。

### 當時提出的保護性解法

- 若 totalPlayers == 3 且 deck.card[51] == 0，則先把 deck.card[51] 和 deck.card[0] 交換。
- 這樣梅花 3 就一定落在前 51 張內。
- 平均發完前 51 張後，必定有人持有梅花 3。
- 最後一張才能正確補給那位玩家。

### findStartPlayer 的細節補強

- 一旦找到持有梅花 3 的玩家，就應立刻設定 startingPlayerID 與 currentPlayerID。
- 然後 break，避免結構上繼續往下跑。

## 14. GameManager 中的整體流程理解

### 後來整理出的流程

- start() 控制總共要玩幾次完整遊戲。
- 每一場遊戲開始時：shuffle、dealCards、findStartPlayer、初始化 currentPlayerID、currentRound。
- 每個玩家輪流進行 takeTurn 或等價邏輯。
- 如果有人 pass，就更新 passState，並檢查是否該 clearTable。
- 如果有人成功出牌，就更新 tableCards、tableHand，並重設 passState。
- 如果有人出完牌，就記錄 finishOrder 或 roundRank。
- 單場遊戲結束後依名次加分。
- 所有遊戲結束後依總積分與最後一場名次做最終排名。

## 15. Rule 模組的責任與骨架

### 一開始的問題

- 使用者不知道整個 Rule 模組應該怎麼下手，也不熟 Rule 類別的 C++ 語法骨架。

### 當時整理出的 Rule 核心責任

- 判斷牌型。
- 比較大小。
- 驗證是否合法。

### 建議資料結構

- 設計 struct Hand 來描述一手牌的判定結果。
- Hand 內可包含：type、compareRank、compareSuit。

### 建議 public function

- evaluate：判斷一手牌的牌型與比較資訊。
- beat 或 beats：判斷玩家出的牌是否比桌面大。
- isValidFirstPlay 或 isValidFP：第一手是否符合梅花 3 規則。

### 建議 private helper

- isPair。
- isStraight。
- isFlush。
- isFullHouse。
- isFourOfAKind。
- getRanks。
- getSuits。

### 語法骨架上的釐清

- Rule 內部函式全部適合宣告成 static。
- Rule 不需要建構子，因為不會建立 Rule 物件。
- 如果要更明確禁止建立物件，可以加上 Rule() = delete;。
- class 裡已宣告 static 的函式，在 cpp 定義時不要再寫 static。
- 正確形式是：
- .h：static Hand evaluate(...);
- .cpp：Hand Rule::evaluate(...) { ... }

## 16. struct Hand 的意義與空桌面狀態

### 當時的疑問

- 不理解 struct Hand 是什麼。
- 不理解 Hand Rule::evaluate(...) 這種寫法。
- 不確定空桌面狀態應該怎麼表示。

### 討論後的理解

- Hand 是資料容器，用來打包一手牌的判定結果。
- Hand Rule::evaluate(...) 表示：Rule 類別裡有一個函式 evaluate，而它的回傳型別是 Hand。
- struct 和 class 完全可以一起使用。

### 關於空桌面的設計選擇

- 可以在 Hand 裡放 bool isEmpty。
- 也可以定義 EMPTY 常數，直接讓 type = EMPTY。
- 這樣做的優點是呼叫端邏輯比較集中。
- 但要小心 EMPTY 和 INVALID 不是同一件事。
- EMPTY 代表桌面目前沒有牌。
- INVALID 代表玩家丟進來的牌型不成立。

## 17. Rule 初版 header 與命名問題

### 曾指出的問題

- isStaight 拼字錯誤，應為 isStraight。
- isPair 不一定非得拆成獨立 helper，但拆了也可以。
- isValidFP(const vector<int>& played, bool Club3) 這種寫法的參數語意不清楚。
- 常數可以考慮改用 constexpr，但用 const int 也可行。
- public 介面以 evaluate、beat、isValidFP 為主就夠了。

## 18. getRanks / getSuits 與越界存取

### 發現的 bug

- 曾經出現 vector<int> ranks; 然後直接寫 ranks[i] = ... 的做法。
- 因為 ranks 一開始是空 vector，這會造成越界存取。

### 當時特別解釋的觀念

- vector<int> ranks; 建立的是 size 為 0 的容器。
- 直接用 ranks[0] = 5 這種方式是在寫不存在的位置。
- operator[] 不做邊界檢查，所以不一定當場編譯錯，但執行時屬於未定義行為。
- 可能 crash，也可能這次沒事、下次才出錯。

### 正確作法

- 用 push_back 新增元素。
- 或一開始就建立固定大小的 vector。

## 19. 五張牌型 helper 的通用原則

### 討論後確認的原則

- isStraight、isFlush、isFullHouse、isFourOfAKind 這些 helper 都應先檢查 cards.size() 是否為 5。
- 如果不是 5 張，應直接回傳 false。
- 這樣可以避免在 ranks[4]、suits[4] 之類的位置出現越界或無意義判斷。

### 為什麼要拆成 private helper

- 是為了讓 evaluate 不要變成又長又雜的巨型函式。
- evaluate 專心處理組合判斷。
- 每個 helper 各做一件事，除錯更容易。
- private 表示這些只是一個 Rule 內部的實作細節。

## 20. isStraight 的設計與特例

### 一開始的問題

- 使用者不確定順子該怎麼寫，尤其是 A、2 的特殊規則。

### 當時整理出的判斷方向

- 先取出五張牌的 rank 並排序。
- 先檢查是否有重複點數。
- 特判 A2345 合法。
- 排除 JQKA2 不合法。
- 其他情況再判斷最大值減最小值是否為 4。

### 這次作業中順子的核心困難

- 順子是最容易出錯的牌型之一。
- 最大牌並不是永遠只看排序後最後一張的自然語意，還要配合本題的 rank 編碼理解。

## 21. isFlush、同花順與責任切分

### 當時的卡點

- 使用者曾想在 isFlush 裡直接依賴 isStraight。
- 也曾問能不能不用額外 flag。

### 最後釐清的觀念

- isFlush 應只負責判斷花色是否全部相同。
- 是否順子是另一件事。
- 同花順應該在 evaluate 裡用 isFlush 和 isStraight 一起組合判斷。
- 如果不想用 flag，可以直接在迴圈裡遇到不同就 return false，最後 return true。

## 22. Full House 與 Four of a Kind 的判定

### 討論後的標準做法

- Full House 排序後只有兩種合法型態：AAABB 或 AABBB。
- Four of a Kind 排序後只有兩種合法型態：AAAAB 或 ABBBB。
- 因此先 sort ranks，再針對固定位置做判斷最直接。

### 本次明確指出的 C++ 陷阱

- a == b == c 不能當作數學上的連等式。
- C++ 會先算 a == b，得到 true 或 false，再拿 true 或 false 去跟 c 比。
- 正確寫法必須拆成：a == b && b == c。
- 這個陷阱直接影響 Full House 和 Four of a Kind 的正確性。

## 23. evaluate function 一開始最卡的地方

### 使用者直接提出的問題

- evaluate function 應該怎麼寫。
- isEmpty 應該怎麼處理。

### 當時整理出的 evaluate 基本邏輯

- played 為空：代表桌面空牌。
- played.size() == 1：單張 SINGLE。
- played.size() == 2 且是 pair：一對 PAIR。
- played.size() == 5：判斷 straight、full house、four of a kind、straight flush。
- 其他張數：INVALID。

### compareRank / compareSuit 的定義

- SINGLE：compareRank 是該張點數，compareSuit 是該張花色。
- PAIR：compareRank 是對子的點數，compareSuit 是對子中較大的花色。
- STRAIGHT：compareRank 是順子的最大牌點數，compareSuit 是最大牌花色。
- STRAIGHTFLUSH：compareRank 是最大牌點數，compareSuit 是最大牌花色。
- FULLHOUSE：compareRank 是三條的點數。
- FOUROFAKIND：compareRank 是四張相同的點數。

## 24. table 什麼時候是空的，以及空 vector 的處理

### 使用者追問的重點

- table 在什麼條件下會是空的。
- evaluate 收到空 vector 到底該回什麼。

### 討論後的結論

- table 會是空的時機有兩個：
- 每一輪剛開始時，桌面還沒有人出牌。
- 上一輪結束後，其他人都 pass，只剩最後有效出牌者重新取得自由出牌權。
- 因此 evaluate 收到空 vector 時，不應視為一般 INVALID，而應視為桌面空牌的特殊狀態。

### 這件事對 beat 的影響

- beat 應先判斷 table 是否為 EMPTY 或 isEmpty。
- 若桌面空牌，任何合法牌型都可以出。

## 25. isEmpty 與 EMPTY 常數的兩種設計

### 使用者的問題

- 是否可以加入 const int EMPTY = -2，然後把 bool isEmpty 刪掉。

### 討論後的結論

- 可以。
- 做法是讓 Hand 的 type 同時表示合法牌型、INVALID、EMPTY。
- 例如 EMPTY = -2，INVALID = -1，其餘合法牌型從 0 開始往上編。
- 若採用這種設計，原本 if (table.isEmpty) 的地方就改成 if (table.type == EMPTY)。

### 這裡特別釐清的語意

- EMPTY 代表桌面沒有牌。
- INVALID 代表牌型不成立。
- 兩者不能混用。

## 26. compareSuit 在不用比花色的牌型裡怎麼定義

### 使用者的疑問

- FULLHOUSE 和 FOUROFAKIND 不比花色，那 compareSuit 該設成什麼。

### 討論後的做法

- 可以把 compareSuit 設成一個佔位值，例如 -1 或 EMPTY。
- 但更清楚的做法是讓 beat 根據 type 決定要不要比花色，而不是靠 compareSuit 的值來暗示規則。

### 延伸問題：用 EMPTY 當 compareSuit 佔位值會不會有問題

- 實作上通常不會立刻壞掉。
- 但語意上會把「桌面空牌」和「這個牌型不比花色」兩件事混在一起。
- 所以比較好的做法是：FULLHOUSE 與 FOUROFAKIND 在 beat 裡直接規定只比 compareRank，不比花色。

## 27. rank 與 suit 是否能綁在一起存

### 使用者的問題

- 有沒有辦法建立一個陣列，讓每張牌的 rank 和 suit 綁在一起。

### 討論後整理出的選項

- 用 vector<pair<int,int>>。
- 用自訂 struct，例如 CardInfo { int rank; int suit; }。
- 直接保留原始 cardID，需要時再用 / 4 和 % 4 拆回 rank、suit。

### 比較後的結論

- 如果目的是排序時讓 rank 和 suit 一起移動，pair 最方便。
- 如果希望欄位名稱更清楚，自訂 struct 可讀性更高。
- 如果只是儲存資料，其實 cardID 本身就已經同時帶有 rank 和 suit 資訊。

## 28. straight 最大牌花色的問題

### 問題根源

- 使用者後來特別問 straight 的最大牌花色怎麼處理。
- 真正的根本原因是曾經把 ranks 和 suits 分開 sort，導致 ranks[i] 和 suits[i] 不再對應同一張牌。

### 討論後的解法

- 先把 rank 和 suit 綁成 pair 再 sort。
- 排序後最後一個 pair 就可以同時提供最大牌的 rank 與 suit。

### A2345 的特例

- 在本題編碼下：3 對應 0，A 對應 11，2 對應 12。
- A2345 排序後是 {0,1,2,11,12}。
- 依大老二規則，A2345 的最大牌是 2，所以最大 rank 是 12。
- 用 pair 排序後，最後一張就是那張 2，因此也能直接取得正確花色。

## 29. 已經先有 ranks 和 suits，能不能再配回去

### 使用者的問題

- 如果 ranks 和 suits 已經各自建立好了，是否還能再配成 pair。

### 討論後的結論

- 可以。
- 只要在還沒把它們各自獨立排序之前，用同一個 index 重新組回去即可。
- 因為 ranks[i] 和 suits[i] 原本都來自 played[i]，所以在原始狀態下是一一對應的。

## 30. 為什麼 sort(pair) 會先照 rank 排序

### 使用者的疑問

- 為什麼 sort(rankSuit.begin(), rankSuit.end()) 會先依 rank 排。

### 當時說明的重點

- C++ 對 pair 的預設比較是字典序。
- 先比 first。
- first 相同時才比 second。
- 所以如果 pair 定義成 {rank, suit}，那 sort 時就會先照 rank、再照 suit。

## 31. beat function 的整體設計

### 使用者的問題

- beat 大概要怎麼寫。

### 當時整理出的流程

- 先檢查 player 的牌型是否合法，INVALID 直接 false。
- 若 table 是 EMPTY，任何合法牌都可出。
- 若 player.type 和 table.type 不同：
- 只有五張牌型之間可以互壓。
- 並且依牌型大小順序比較：STRAIGHT < FULLHOUSE < FOUROFAKIND < STRAIGHTFLUSH。
- 若牌型相同：
- 先比 compareRank。
- compareRank 相同時，再視牌型決定是否要比 compareSuit。
- FULLHOUSE 與 FOUROFAKIND 只比 rank，不比花色。

### 這裡釐清的規則

- 單張不能拿去壓對子。
- 對子不能拿去壓單張。
- 只有五張牌型之間才有牌型大小可比。

## 32. 出牌合法性流程該怎麼接進 GameManager

### 當時整理出的流程

- 玩家輸入一組牌後，先整理成 vector<int> playedCards。
- 如果桌面不是空的，先檢查張數是否與桌面相同。
- 用 Rule::evaluate(playedCards) 判斷牌型是否合法。
- 若 evaluate 結果是 INVALID，代表不能出。
- 若桌面不空，再用 Rule::beat(playedHand, tableHand) 檢查是否真的比桌面大。
- 若是整場遊戲第一手，再用 Rule::isValidFP(playedCards) 驗證是否包含梅花 3。

### 這段設計的意義

- GameManager 不自己判順子、葫蘆、鐵支。
- GameManager 只決定什麼時候呼叫 evaluate、beat、isValidFP。
- tableHand 快取起來之後，下一位玩家不用反覆 evaluate 同一組桌面牌。

## 33. getBotPlay 應該回傳什麼

### 當時的設計提醒

- 曾出現過一版註解寫成 getBotPlay 回傳 cardID。
- 但若人類玩家輸入流程是回傳手牌 index，Bot 最好也維持相同格式。
- 否則主流程會分裂成兩套處理方式。

## 34. 單獨編譯 rule.cpp 為什麼出現 _main 錯誤

### 使用者貼出的錯誤

- g++ rule.cpp 後出現：
- Undefined symbols for architecture arm64
- _main referenced from initial-undefines

### 討論後的結論

- 這不是 rule.cpp 本身的語法錯誤，而是 link 階段找不到 main。
- g++ 檔名.cpp 預設不是只有編譯，還會嘗試連結成可執行檔。
- 但 rule.cpp 本身沒有 main，所以 linker 會報錯。

### 衍生出的正確觀念

- 如果要編出整個程式，必須把含有 main 的檔案與其他相關 cpp 一起編譯。
- 如果只是想檢查單一 cpp 是否有語法或型別錯誤，就不能直接用 g++ rule.cpp。

## 35. 只想單獨檢查一個 cpp 有沒有錯，該怎麼做

### 使用者的追問

- 如果只是想單獨編譯、看 rule.cpp 有沒有錯誤，該怎麼下指令。

### 當時給出的做法

- 使用 g++ -c rule.cpp。
- -c 的意思是只編譯，不連結。
- 這樣會產生 .o 物件檔，但不需要 main。
- 適合拿來做單檔語法與型別檢查。

## 36. CMakeLists.txt 的基本寫法

### 使用者的問題

- 想知道這份 hw2 作業的 CMakeLists.txt 應該怎麼寫。

### 當時整理出的基本結構

- cmake_minimum_required(VERSION 3.10)
- project(hw2)
- set(CMAKE_CXX_STANDARD 17)
- add_executable(hw2 main.cpp card.cpp player.cpp bot.cpp rule.cpp gameManager.cpp)

### 當時補充的使用流程

- 建立 build 資料夾。
- 進入 build 後執行 cmake ..。
- 再執行 make。
- 最後執行產生出的程式。

## 37. 對程式邏輯檢查時實際指出過的風險

### 中途曾指出的結構風險

- 在某個版本的 rule.cpp 中，evaluate 內曾同時混進兩段處理五張牌的邏輯。
- 這種情況容易造成大括號不匹配、else if 重複、邏輯互相覆蓋或編譯失敗。

### 中途曾指出的語意風險

- EMPTY 同時拿來表示桌面空牌與 compareSuit 佔位值，語意上有混淆風險。
- ranks 和 suits 分開排序會破壞同一張牌的對應關係。
- Full House 與 Four of a Kind 若寫成連續 == 判斷，邏輯會出錯。
- tableHand 只能比較大小，不能拿來印出桌面內容。

## 38. 這次 session 內直接問過的問題總表

- GameManager 應該做哪些事。
- 作業需求完整規則如何映射成 GameManager。
- totalGames 到底是完整遊戲次數還是回合數。
- remove 多張牌要怎麼設計。
- removeCards 參數該傳什麼型別。
- vector 的 for 迴圈和反向刪除要怎麼寫。
- sortCards 應該放在 Player 還是 GameManager。
- 為什麼 sortCards 雖然是 public 仍然出現不能存取。
- removeCard 錯誤訊息如何顯示牌面。
- Rule 模組該怎麼設計。
- Rule 要用哪些 function，語法骨架怎麼寫。
- struct Hand 是什麼，Hand Rule::evaluate 是什麼。
- pass 邏輯該寫在哪裡。
- Rule 要不要寫建構子。
- 玩家打出的牌、桌面牌、桌面牌型該由誰保存。
- 需不需要 lastPlayedPlayerID。
- 需不需要 takeTurn。
- GameManager 建構子裡能不能找先手。
- 三人局多出的一張牌怎麼處理。
- 如果最後一張剛好是梅花 3 怎麼辦。
- findStartPlayer 找到人後要不要 break。
- 為什麼需要 tableHand。
- getBotPlay 應該回傳什麼格式。
- currentPlayerID 和 startingPlayerID 的差別。
- Card deck; 和 Card deck(); 的差別。
- evaluate function 該怎麼寫。
- isEmpty 或 EMPTY 該怎麼設計。
- table 什麼時候會是空的。
- evaluate 收到空 vector 要怎麼處理。
- 不比花色的牌型 compareSuit 要怎麼定義。
- 用 EMPTY 當 compareSuit 會不會有問題。
- 是否能建立一個結構把 rank 和 suit 綁在一起。
- straight 的最大牌花色怎麼找。
- 已經建立的 ranks 和 suits 能不能再配起來。
- 為什麼 sort(pair) 會先照 rank 排。
- beat function 大概要怎麼寫。
- g++ rule.cpp 為什麼報 _main 找不到。
- 如果只是想單獨檢查單一檔案，該怎麼編譯。
- CMakeLists.txt 該怎麼寫。

## 39. 本次 session 最終累積出的關鍵心得素材

### 設計面

- Player、Rule、GameManager 的職責一定要先切清楚，不然函式很容易放錯地方。
- GameManager 真正困難的地方不是寫一個 while 迴圈，而是整理狀態：currentGame、currentRound、currentPlayerID、startingPlayerID、passState、tableCards、tableHand、finishOrder。
- Rule 適合做成純 static 的工具型類別。
- Hand 很適合拿來封裝牌型與比較資訊，但若要順便表示空桌面，必須明確區分 EMPTY 與 INVALID。
- tableCards 和 tableHand 要分工清楚，前者負責顯示與保存實際牌面，後者負責比較。

### 語法面

- 非靜態成員函式不能用類別名直接呼叫。
- class 中宣告 static 成員函式後，cpp 定義時不要再寫 static。
- vector 尚未有元素時，不能直接用 v[i] = ... 寫入。
- 刪除 vector 多個元素時，要注意 erase 造成的索引位移。
- C++ 的 a == b == c 不是數學上的連等，必須拆成 &&。
- g++ 檔名.cpp 預設會進入連結階段，不只是單純檢查語法。

### 規則面

- 順子是整份作業最容易出錯的牌型之一，尤其是 A2345 合法與 JQKA2 不合法的特判。
- 同花、順子、同花順的責任要拆清楚，不要把 isFlush 寫成依賴 isStraight。
- Full House 與 Four of a Kind 適合靠排序後的固定型態判斷。
- STRAIGHT、FULLHOUSE、FOUROFAKIND、STRAIGHTFLUSH 的大小順序必須在 beat 裡明確落實。
- straight 的比較若要正確取到最大牌花色，rank 和 suit 必須一起排序，不能分開 sort。

### 流程面

- 第一手是否包含梅花 3、桌面何時清空、所有人都 pass 後誰重新取得自由出牌權，都是 GameManager 必須正確管理的流程點。
- 三人局發牌規則與梅花 3 edge case 是最具代表性的特殊規則。
- 先把規則與資料結構打穩，再做完整流程與 AI，開發會順很多。

## 40. 可直接拿去寫心得的總結段落

這次在 oop/hw2 大老二作業中，真正困難的地方不只是把牌型判斷寫出來，而是一步步釐清各模組的責任與資料狀態。前半段最大的收穫是把 Player、Rule、GameManager 的分工切清楚，並理解桌面牌、桌面牌型、pass 狀態、先手、名次與計分都應由 GameManager 管理；後半段則集中在 Rule 的細節，像是 evaluate 如何定義、EMPTY 和 INVALID 的差別、straight 最大牌花色怎麼找、Full House 與 Four of a Kind 的比較該怎麼寫，以及 C++ 常見陷阱像是越界存取、連續等號與編譯連結概念。整個過程反覆出現的共通點是：只要資料結構的語意沒有先講清楚，後面的函式就會越寫越混亂；一旦把 compareRank、compareSuit、tableCards、tableHand、passState 這些角色定清楚，整個大老二的流程就會開始變得可控。

## 41. 後期真正開始把 GameManager.cpp 與 main.cpp 補成可執行版本

### 使用者需求

- 使用者後來不只停留在設計討論，而是明確要求：
  - 根據 header 開始實作 gameManager.cpp
  - 並完成 main.cpp

### 當時遇到的實際問題

- GameManager 雖然知道大方向，但要真的落地時，才發現 Player 既有介面不夠。
- 需要能讀手牌、判斷是否為人類、依 cardID 刪牌、清空整副手牌，否則 GameManager 很難接完整遊戲流程。

### 後來實際補上的內容

- Player 額外補上：
  - clearCards()
  - removeCardById()
  - removeCardsById()
  - humanControlled()
  - getCards()
  - hasCard()
- GameManager 實際補成完整流程：
  - clearTable()
  - printTable()
  - printHand()
  - printRoundInfo()
  - printRoundScore()
  - gameFinish()
  - shouldClearTable()
  - isLegalPlay()
  - applyPlay()
  - startGame()
  - resetGame()
  - getHumanPlay()
  - getBotPlay()
  - assignScore()
  - start()
  - printFinalRank()
- main.cpp 後來也不再只是讀數，而是：
  - 透過 readNumber() 限制輸入範圍
  - 建立 GameManager
  - 呼叫 start() 與 printFinalRank()

### 驗證

- 有做一般編譯
- 也做了 -Wall -Wextra 嚴格編譯
- 修掉過程中出現的警告，例如 size_t / int 比較與初始化順序問題
- 用 2 人局 smoke test 確認至少能跑到 Final Rank

## 42. 使用者貼正式規格後，曾經回頭檢查哪些地方和作業要求不一致

### 當時重新對照規格後找出的落差

- 還沒有印出每局開始時的出牌順序
- 還沒有顯示上一手出牌玩家
- assignScore() 還不是固定 4 / 3 / 2 / 1
- printFinalRank() 同分時還沒有用最後一輪名次比較
- A2345 的大小比較仍有疑慮

### 後來依照使用者明確要求實際修改的部分

- assignScore() 改成固定 4 / 3 / 2 / 1
- printFinalRank() 同分時改用最後一輪名次當 tie-break
- 每局重新發牌後會印出完整出牌順序
- 助教回合的桌面與手牌顯示流程經檢查後確認原本已存在，因此保留

### 當時額外補上的 helper

- 為了支援最後一局名次 tie-break，曾新增 getRankPlace() 之類的輔助邏輯

## 43. bot.py 與 bot.cpp 的落差，以及 Bot 真正落地

### 使用者需求

- 使用者要求完成 bot.py，並且希望語法不要太難

### 當時的現場狀況

- 專案其實是 C++ 專案
- 目錄裡存在的是 bot.h 與 bot.cpp，沒有 bot.py

### 後來的處理方式

- 依專案現況在 bot.h / bot.cpp 中完成 Bot 類別，而不是新建 Python 檔
- 讓 Bot 繼承 Player
- 主要介面是：
  - Bot(const Player& player)
  - choosePlay(const Hand& tableHand, bool firstPlay)

### 初版 Bot 策略

- 桌上有牌時：找能壓過桌面的最小合法牌
- 桌上空時：
  - 先看點數最小的牌
  - 如果能組成合法五張牌，就優先出五張
  - 否則找 pair
  - 再不行才出單張

### 後續發現的問題

- 這個「空桌時一定要含 smallestRank」的想法，後來被發現其實會把「第一手」和「一般清桌後領出」混在一起
- 因此在後面的 review 修正階段又被調整

## 44. namespace 問題在後期又被問過，而且有問到不用 namespace 的替代寫法

### 使用者後來問的不是只有 namespace 是什麼

- 還追問了：
  - 可不可以完全不用 namespace
  - gameManager.cpp 和 bot.cpp 裡的匿名 namespace 到底是做什麼

### 當時給出的整理

- 匿名 namespace 用來把 helper 限制在單一 .cpp 內
- 若真的不用 namespace，也可以改用 static file-scope function
- 兩者都能限制可見範圍，但匿名 namespace 是較推薦的 C++ 寫法
- 匿名 namespace 也不只能包函式，還可以包 class 或型別

## 45. Turn 改成 Round，以及 pass 後鎖死到清桌這條規則，是後期一個很大的修正點

### 使用者提出的具體要求

- Turn 改成 Round
- currentRound 的定義改成「所有還在局內的玩家都完成一次行動後才加 1」
- pass 之後，若 table 還沒清空，之後都不能再出牌
- 直到 clearTable() 後 passState 才重置

### 同時出現的實際 bug

- 使用者實測時發現：
  - table 已清空
  - 想出兩張牌
  - 第一次輸入格式錯誤被判 invalid
  - 第二次輸入格式正確卻被判 illegal play

### 當時真正抓到的核心問題

- currentRound 同時被拿來表示：
  - 畫面上的第幾 round
  - 整局第一手是否已經出過
- 這兩個概念耦合在一起，導致 table 清空後或 invalid 重輸入時，第一手規則會被錯誤套用

### 後來實際採取的修法

- 新增 roundActionCount
- 新增 firstPlayDone
- 新增 finishTurn()
- 讓 currentRound 只負責顯示與輪次統計
- 讓 firstPlayDone 單獨負責「第一手是否已完成」
- isLegalPlay() 不再看 currentRound == 1，而改看 !firstPlayDone
- applyPlay() 成功時設 firstPlayDone = true
- passState 只在 clearTable() 時重置

### 這次修正帶來的額外邊界問題與補強

- 後來又發現：
  - 若某玩家剛出完牌，剩下的 active players 其實都已經 pass
  - table 應該立刻清掉
- 因此又抽出了 clearTableAndSetNextPlayer()，把清桌與決定下一位玩家的邏輯集中處理

### 驗證方式

- get_errors
- grep currentRound / firstPlayDone / passState
- 重新編譯
- 2 人與 4 人的 smoke test
- 篩輸出確認 Round、Invalid input、already passed、Table cleared 等訊息是否如預期

## 46. CMakeLists.txt 的請求在 session 後期真的有再次出現，但目前工作區看不到成果檔

### 已知事實

- 使用者曾正式提出要生成 CMakeLists.txt 並教怎麼使用
- transcript 可確認當時有開始：
  - 讀 main.cpp
  - 列出 oop/hw2 目錄結構

### 目前可確認到的限制

- 現在工作區中沒有 CMakeLists.txt
- transcript 可見片段也沒有保留後續建立結果

### 因此在心得裡可以誠實寫成

- 這個需求在 session 中確實出現過
- 當時有先開始盤點結構
- 但以目前保留下來的資料，無法確認最後是否真的完成檔案建立

## 47. Claude review 是後期最完整的一次逐條驗證

### 使用者做了什麼

- 直接貼上一整段 Claude Opus code review
- 要求逐條檢查「哪些問題是真的，哪些不是」
- 只有真的有問題的地方才修改

### 當時的重要原則

- 不照單全收
- 因為有些 review 項目和使用者前面已經指定的規則相衝突

### 後來判定為真的，並且有修改的項目

- A2345 順子 / 同花順 compare 錯誤
- Rule::beat() 對 EMPTY / INVALID 防呆不足
- Rule::isStraight() 裡重複檢查寫法太怪
- isFlush 命名誤導，後來改成 isStraightFlush
- Bot 在 table 為空時過度強迫包含 smallestRank
- tableCardCount() 把 INVALID 當成 5 張
- getHumanPlay() 在 stdin EOF 會死循環
- findStartPlayer() 找到梅花 3 後沒 break
- removeCards() 遇到亂序 indexes 可能刪錯
- removeCardById() 找不到 cardID 時靜默忽略
- assignScore() 裡 point < 0 是死碼

### 後來判定為不改的項目與原因

- JQKA2 是否合法：
  - 沒改
  - 因為目前專案原註解本來就把它排除為 invalid
- passState 是否應該讓玩家下一輪可再出：
  - 沒改
  - 因為使用者前面已明確指定 pass 後要等 clearTable
- Bot 多型模型、五層 loop、Card 封裝：
  - 沒改
  - 因為這些偏向重構建議，不是立即造成錯誤的邏輯 bug
- 三人發牌 swap 是否會少發牌：
  - 沒改
  - 因為重新推演後判定目前不會少發一張
- printFinalRank 用最後一局名次當 tie-break：
  - 沒改
  - 因為這是本 session 前面依使用者需求刻意改成的規則

## 48. Claude review 修正過程中，還額外暴露出兩個小插曲

### 小插曲 1：新 helper 直接呼叫 private function

- 一開始在 rule.cpp 新增 getStraightCompareCard() 時，曾直接呼叫 Rule::getRanks()
- 但 Rule::getRanks() 是 private，file-local helper 不能直接呼叫
- 後來立刻改成在 helper 內自己從 cardID / 4 組出 ranks

### 小插曲 2：有一次編譯是在錯的工作目錄下執行

- 原本直接跑：
  - g++ -std=c++11 -Wall -Wextra main.cpp gameManager.cpp bot.cpp player.cpp card.cpp rule.cpp -o a
- 但當時 terminal 不在 hw2 目錄，因此出現 no such file or directory
- 後來改成：
  - cd /Users/tingruih/Desktop/cpp/oop/hw2 && g++ ...

## 49. 後期實際做過的驗證，比前期設計討論更偏向可執行測試

### 實際做過的驗證種類

- get_errors 檢查 gameManager、rule、bot、player 等檔案
- -Wall -Wextra 嚴格編譯完整 hw2 專案
- 臨時寫 Rule 測試驗證：
  - A2345 type=2 rank=2
  - 34567 beats A2345=1
  - A2345 beats 34567=0
  - JQKA2 type=-1
- EOF 測試：
  - 只輸入玩家數與局數後就讓 stdin 結束
  - 確認不會再陷入無限 Invalid input
- 4 人局 invalid/pass smoke test：
  - 確認 Bot、Rule、passState、Round 邏輯一起運作時仍能完整結算

### 這段可直接變成心得中的一句話

- 後期最大的改變不是再加功能，而是開始用更具體的測試手法驗證已修過的邏輯，例如 EOF、A2345 比較、4 人局 invalid/pass 流程，而不是只靠肉眼讀程式推斷。

## 50. report.md 與 logs.md 其實也是作業後期的一部分

### report.md 的情況

- 準備交作業時，曾發現 report.md 是空的
- 因此後來重新讀 main、Card、Player、Rule、Bot、GameManager，整理成完整作業說明文件

### logs.md 的情況

- 最後使用者又要求把整個 session 內所有與 oop/hw2 有關的紀錄都寫進 logs.md
- 而且特別強調：
  - 不管多小的困難或問題，只要出現在對話紀錄中就要保留

### 這對心得整理的意義

- 代表最後需要的不只是結果，還要保留「過程」
- 包含：
  - 哪裡一開始理解錯
  - 哪裡是規則選擇而非 bug
  - 哪裡是 review 提到但最後沒有採納
  - 哪些地方是透過實測才抓到問題