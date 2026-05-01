# TheBigTwo

一個使用 C++ 撰寫的命令列大老二遊戲。程式會建立一名真人玩家與多名 bot，依照目前實作規則進行多局對戰，並在每局結束後累積分數、輸出最終排名。

## 編譯指令
```bash
```bash
g++ -std=c++11 main.cpp rule.cpp player.cpp gameManager.cpp card.cpp bot.cpp -o a
./a
```
```