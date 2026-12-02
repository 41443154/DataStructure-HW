


### 資料結構作業三

#### 解題說明

這次作業是用 C++ 的環狀鏈結串列來儲存及操作一元多項式  每一項儲存整數係數和非負整數指數  最後一個節點會指回頭節點

##### 解題策略

1. 先製作 ChainNode  Chain 和 ChainIterator
2. 使用 Term 儲存係數及指數  再利用 Chain 製作 Polynomial
3. 實作輸入輸出  拷貝  賦值  析構  加減乘法及代入求值
4. 使用 AvailableList 共用及回收節點
5. 在 main 按照題目 a 到 i 的順序測試

完整程式碼另外放在 cpp 檔案中  以下只擷取需要說明的部分

---

#### 開發報告與函式實作細節

### 0 提前命名與向前宣告

一開始會使用提前命名這個寫法主要是覺得好玩  想試試看能不能先把後面會用到的類別名稱宣告好  再照自己的順序把各個 class 寫出來

這個寫法正式來說叫做向前宣告 Forward Declaration

```cpp
template<class T> class Chain;
template<class T> class ChainIterator;
template<class T> class AvailableList;
template<class T> class Polynomial;
```

因為 ChainNode 裡面會用到 friend class Chain 和 ChainIterator  但是這兩個類別還沒寫到  所以先讓編譯器知道後面會有這些類別

Chain 裡面也會用到 AvailableList 的參考  先宣告名稱就能讓編譯器知道這是一個型別  不用為了互相使用而一直調整 class 的排列順序

```cpp
template<class T> istream& operator>>(istream& is, Polynomial<T>& x);
template<class T> ostream& operator<<(ostream& os, const Polynomial<T>& x);
```

這兩行也是先宣告後面會實作的輸入和輸出運算子  因為 Polynomial 裡面會用 friend 讓它們存取 private 的資料

提前宣告不是提前建立物件  這時候還沒有配置節點的記憶體  只是先告訴編譯器名稱和型別  真正的類別內容還是要在後面寫出來  像是實際建立物件時就必須知道完整的類別定義

原本只是想試試這個寫法  後來發現用在這份有好幾個 class 互相使用的作業上也滿方便的

---

### 1 節點類別 `ChainNode<T>`

這次沒有直接把係數跟指數寫死在節點裡面  而是沿用原本 ChainNode 的 `data` 跟 `link` 設計  讓 Chain 可以存一般資料  也可以存多項式的 Term  這樣之後如果要存其他資料就不用重寫 ChainNode

* `T data` 存放節點的資料
* `ChainNode<T>* link` 指向下一個節點
* `friend` 讓 Chain  ChainIterator 和 AvailableList 可以操作 private 裡面的 data 與 link  外部則不能直接改節點的連結

##### `ChainNode(T data, ChainNode<T>* link)`

```cpp
this->data = data;
this->link = link;
```

使用 this 是因為參數名稱和成員變數名稱相同  `this->data` 是這個節點自己的資料  右邊的 data 是傳進來的資料

宣告時使用 `T()` 當預設值  因此建立頭節點時不需要另外傳入資料  link 沒有指定時先設成 nullptr  真正插入串列時再接上其他節點

---

### 2 環狀鏈結串列 `Chain<T>`

* `first` 指向頭節點  頭節點不算多項式的一項
* `last` 指向最後一個節點  因此尾端插入不用每次從頭走到尾
* `size` 記錄資料節點的數量  不包含頭節點
* `available` 是回收串列的參考  每條 Chain 可以使用 main 裡面同一份回收串列

有頭節點的好處是空串列跟有資料的串列可以使用相同的插入方式  不需要特別處理第一筆資料  有 last 時整串回收也能直接修改頭尾的連結  不需要再走一次串列

```text
first                    last
  |                        |
Header -> 3x^2 -> 2x -> 1
  ^                        |
  +------------------------+
```

##### `Chain(AvailableList<T>& a)` 建構子

```cpp
first = available.GetNode();
last = first;
first->link = first;
size = 0;
```

先拿一個節點當頭節點  因為目前沒有任何資料  所以 last 也指向 first  再讓頭節點的 link 指回自己  就形成一條空的環狀串列

建構子前面的 `: available(a)` 是初始化參考成員  讓這條 Chain 使用傳進來的回收物件  不是再複製一份回收串列

##### `Chain(const Chain<T>& a)` 拷貝建構子

```cpp
ChainNode<T>* current = a.first->link;
while (current != a.first) {
    InsertBack(current->data);
    current = current->link;
}
```

先建立自己的頭節點  再從 a 的第一筆資料開始一項一項複製  `InsertBack` 會另外取得節點  所以兩條串列的資料內容一樣  但是節點位址不同

只有 available 是共用的  正在使用中的資料節點不共用  這樣修改其中一條串列才不會影響另一條

##### `operator=` 賦值運算子

```cpp
if (this == &a) return *this;
Clear();
```

如果直接清空自己再複製  遇到 `a = a` 時會連來源資料一起清掉  因此前面先比較兩個物件的位址  是同一個物件就直接回傳

如果不是同一個物件  就先用 Clear 回收舊資料  再像拷貝建構子一樣逐一插入來源資料  最後 `return *this` 回傳自己  原本的 available 參考不需要改變

##### `IE()` 與 `Size()`

IE 用 `first == last` 判斷串列是不是空的  因為空串列時尾端就是頭節點  並不是 first 等於 nullptr

Size 直接回傳 size  每次插入加一  刪除減一  清空設回零  因此不用另外走訪串列計算項數

##### `InsertBack(T data)` 尾端插入

```cpp
ChainNode<T>* newNode = available.GetNode(data);
newNode->link = first;
last->link = newNode;
last = newNode;
size++;
```

先取得新節點  讓它指回頭節點  再讓原本最後一個節點接上 newNode  最後才更新 last

如果原本是空串列  last 就是 first  同樣的寫法也可以直接把第一筆資料接上去  不需要為空串列額外寫一套插入方式

##### `Insert(int index, T data)` 指定位置插入

先檢查 index 有沒有超出範圍  index 等於 size 時代表要插在最後面  直接使用 InsertBack 就好

其他位置則從頭節點開始走 index 次  讓 current 停在插入位置的前一格

```cpp
newNode->link = current->link;
current->link = newNode;
```

這兩行順序不能顛倒  假設原本是 A 指向 B  現在想把 C 插在中間  就要先讓 C 指向 B  再讓 A 指向 C  否則原本指向 B 的位址可能就找不到了

##### `Delete(int index)` 刪除指定節點

```cpp
ChainNode<T>* temp = current->link;
current->link = temp->link;
if (temp == last) last = current;
available.RetNode(temp);
size--;
```

跟 Insert 一樣先找到目標節點的前一格  用 temp 記下要刪除的節點  再讓 current 的 link 跳過 temp

如果刪掉的是最後一個節點  last 要改成 current  如果剛好刪掉唯一的資料節點  last 就會重新指向 first  變回空串列

這裡不用 delete  因為 temp 還要放回回收串列給下次使用  RetNode 會改掉 temp 的 link  所以一定要先把原本環狀串列接好再回收

##### `Set(iterator current, T data)` 修改資料

Iterator 的 `operator*` 和 `operator->` 回傳的是唯讀資料  所以需要修改係數時交給 Chain 處理

Set 先排除 nullptr 以及頭節點  再修改 current 所指節點的 data  不需要改動任何 link  也不用重新配置節點  呼叫時必須傳入這條串列的有效資料節點

##### `Clear()` 清空資料

```cpp
if (!IE()) available.RetList(first->link, last, size);
first->link = first;
last = first;
size = 0;
```

如果不是空串列  就把第一個資料節點到 last 整串還回去  頭節點不會回收  因為這個物件還要繼續使用

回收完成後重新讓 first 指回自己  last 也改回 first  整條串列就回到剛建立的狀態

##### `~Chain()` 析構函式

```cpp
available.RetList(first, last, size + 1);
```

與 Clear 不同  物件已經不需要使用了  所以連頭節點都一起回收  因此傳入的節點數量是 size 加一  即使原本是空串列也會回收一個頭節點

##### `Begin()`  `End()` 與 `Pool()`

Begin 回傳 first 的下一個節點  End 回傳頭節點本身  所以空串列時 Begin 就會等於 End  走訪時只要比較有沒有走回頭節點即可

Pool 回傳目前使用的 AvailableList 參考  加減乘建立新的多項式時就可以繼續使用同一份回收串列  不用另外建立新的回收物件

---

### 3 迭代器類別 `ChainIterator<T>`

Iterator 把走訪串列需要的指標操作包在一起  讓 Polynomial 不用一直處理 link

##### `ChainIterator(ChainNode<T>* current)`

使用 `this->current = current` 記下目前走到哪個節點  這個指標只是用來走訪資料  不負責配置或回收節點

##### `operator*()` 與 `operator->()`

```cpp
return current->data;
```

星號運算子回傳節點裡面的 data  例如 `*aHere` 就可以取得整個 Term  加法時可以直接交給 InsertBack 複製這一項

```cpp
return &current->data;
```

箭頭運算子回傳 data 的位址  因為這次係數跟指數是放在 Term 裡面  所以回傳的是 Term 的位址而不是 ChainNode 的位址  這樣就能使用 `aHere->coef` 讀取係數

兩個函式都使用 const 限制外部修改資料  走到 End 後不能再把頭節點當成正常多項式資料來讀取

##### `operator++()`

```cpp
current = current->link;
return *this;
```

把 current 移動到下一個節點  再回傳目前的 Iterator 自己  所以在 Polynomial 裡面只要寫 `++aHere` 就可以往下一項移動

##### `operator==()` 與 `operator!=()`

直接比較兩個 Iterator 的 current 位址  而不是比較 data  因為即使兩個節點裡面存相同的資料  也不代表它們是同一個節點

---

### 4 多項式單項類別 `Term<T>`

例如 `3x^2` 的係數是 3  指數是 2  所以可以用 Term 存起來  再將 Term 放進 ChainNode 的 data

##### `Term(T coef, int exp)`

建構子將傳入的係數與指數存進成員變數  預設都是 0  這樣沒有傳資料的頭節點也能正常建立

##### `Coef()` 與 `Exp()`

分別回傳係數和指數  輸出運算子可以透過這兩個函式讀取 Term 的 private 資料  不需要把 Term 的成員直接開放給所有外部函式

---

### 5 多項式類別 `Polynomial<T>`

使用 `Chain<Term<T>> poly` 儲存多項式  每一項都是一個 Term  串列內部維持指數由大到小排列  不會留下相同指數的兩項  也不儲存係數為 0 的項

##### `Polynomial(AvailableList<Term<T>>& available)` 建構子

利用 `: poly(available)` 建立內部的 Chain  並把同一份回收串列交給它  此時多項式只有頭節點  代表零多項式

##### `Polynomial(const Polynomial<T>& a)` 拷貝建構子

利用 `: poly(a.poly)` 呼叫 Chain 的拷貝建構子  Chain 已經處理好逐項複製的部分  所以不用再另外寫一次迴圈

##### `operator=` 賦值運算子

```cpp
if (this == &a) return *this;
poly = a.poly;
return *this;
```

先防止自己賦值給自己  再交給 Chain 的賦值運算子處理節點回收與複製  因此 Polynomial 不需要直接碰底層的節點位址

##### `~Polynomial()` 析構函式

雖然函式裡面沒有另外寫 delete  但 Polynomial 解構時  內部的 poly 也會自動解構  所以 Chain 的析構函式會把節點整串還回 available

如果在這裡另外手動解構 poly  反而可能造成同一批節點被回收兩次

##### `InsertTerm(T coef, int exp)` 插入與合併同類項

這是輸入和乘法會共用的函式  主要是讓每次插入後的指數都保持由大到小排列

先判斷 coef 是不是 0  如果是就直接 return  因為零項不需要佔用一個節點

再利用 current 從第一項開始找  index 則記錄目前是第幾個資料節點

```cpp
if (current->exp == exp) {
    T sum = current->coef + coef;
    if (sum == 0) poly.Delete(index);
    else poly.Set(current, Term<T>(sum, exp));
    return;
}
if ((current->exp) < exp) break;
```

如果遇到相同的指數  就把兩個係數相加  結果為 0 就刪除整項  否則只修改原本節點的資料  不需要再插入新節點

如果目前節點的指數比新項小  代表新項應該放在目前這一項的前面  因此跳出迴圈  最後使用 `poly.Insert(index, Term<T>(coef, exp))` 插入

例如原本有 `6x^7 + 4x^5`  插入 `2x^6` 後會變成 `6x^7 + 2x^6 + 4x^5`  再插入 `-2x^6` 就會把中間那項刪掉

這種寫法雖然可能先用 Iterator 找一次位置  再由 Chain 走一次到指定位置  但邏輯比較容易理解  時間複雜度仍然是 O(n)

原本想讓使用者依照題目規定從大到小輸入指數  但輸入順序錯了還要重新輸入有點麻煩  剛好乘法也需要合併同類項  所以讓輸入和乘法共用 InsertTerm  不過這樣輸入 n 項的最差時間會從 O(n) 變成 O(n^2)

##### `operator>>` 輸入運算子

先讀取項數 n  再透過 for 迴圈讀取 n 組係數和指數  `is.fail()` 用來判斷數字是否讀取失敗  負數項數或負數指數則使用 while 要求重新輸入

```cpp
Polynomial<T> temp(x.poly.Pool());
```

先建立暫時多項式 temp  每讀到一組資料就使用 InsertTerm 插入  因此使用者不必自己排序  相同的指數也會自動合併

全部輸入完成後才執行 `x = temp`  如果讀取到一半發生錯誤  原本 x 的內容就不會被清掉  temp 離開函式時會自動解構並回收節點

##### `operator<<` 輸出運算子

先使用 `x.poly.Size()` 輸出項數  再用 Iterator 依序輸出係數和指數  例如 `3x^2 + 5` 會輸出 `2 3 2 5 0`  空多項式則只會輸出 0

回傳 os 是為了讓輸出可以接著使用 `<<`  例如 `cout << a << endl`

這個函式保留老師指定的數字格式  主程式畫面另外使用 Display 印出數學算式

##### `operator+` 多項式加法

建立空的 result  使用 aHere 和 bHere 分別從 A 和 B 的第一項開始走

* A 的指數較大時  先將 A 這一項接到 result 尾端  只移動 aHere
* B 的指數較大時  先將 B 這一項接到 result 尾端  只移動 bHere
* 指數相同時  將係數相加  不為 0 才插入  兩個 Iterator 都往下一項移動

其中一邊走完後  再用另外兩個 while 把還沒走完的資料接上去  因為兩邊原本就是排序過的  所以可以直接使用 InsertBack  不用每次都重新尋找插入位置

例如 A 為 `3x^2 + 2x + 1`  B 為 `2x + 4`  先放入 `3x^2`  再合併得到 `4x` 和 `5`  最後結果為 `3x^2 + 4x + 5`

##### `operator-` 多項式減法

比較指數的方式跟加法一樣  但是 B 的項是被減掉的  所以遇到只有 B 有的指數時  係數一定要變號

```cpp
T coef = -bHere->coef;
result.poly.InsertBack(Term<T>(coef, bHere->exp));
```

指數相同時使用 `aHere->coef - bHere->coef`  結果是 0 就不存入  當 A 走完後如果 B 還有剩下的項  一樣要先變號再插入

例如 `3x^2 + 2x + 1` 減去 `2x + 4`  得到 `3x^2 - 3`  中間的 x 項相消  串列裡面就不會留下係數為 0 的節點

##### `operator*` 多項式乘法

```cpp
T coef = aHere->coef * bHere->coef;
int exp = aHere->exp + bHere->exp;
result.InsertTerm(coef, exp);
```

外層 while 每次取出 A 的一項  內層 while 從 B 的第一項開始走  讓 A 的每一項都和 B 的每一項相乘  相乘後的係數做乘法  指數做加法

bHere 必須在外層 while 裡面重新宣告並指向 B 的第一項  否則第一輪走完後就不會再乘到 B 的資料

每次算出一項都交給 InsertTerm  這樣相同指數的結果就會直接合併  不用先把所有乘出來的項存到另一條串列才整理

例如 `x + 1` 乘上 `x + 1`  依序得到 `x^2`  `x`  `x`  `1`  兩個 x 會合併成 `2x`  最後結果為 `x^2 + 2x + 1`

##### `Evaluate(float x)` 代入求值

```cpp
result += current->coef * pow(x, current->exp);
```

使用 Iterator 將每一項走過一次  用 pow 算出 x 的指定次方  再乘上係數並加到 result  如果多項式是空的  while 不會執行  最後直接回傳 0

x 和 result 使用 float  是因為代入的值可能有小數  不應該因為多項式係數為 int 就把小數結果去掉

##### `Display()` 顯示數學算式

先判斷是不是零多項式  如果是就直接印 0  否則使用 bool first 判斷是不是第一項

第一項為正數時不用印加號  負數則印負號  後面的項才依照係數的正負印出加號或減號

```cpp
if (coef != 1 || exp == 0) cout << coef;
if (exp > 0) cout << "x";
if (exp > 1) cout << "^" << exp;
```

係數為 1 的 x 項可以省略數字  但常數 1 不能省略  指數為 0 時不印 x  指數為 1 時只印 x  指數大於 1 才需要印次方符號

coef 先存到 long long  再處理負號  可以避免 int 最小值直接取負時超出 int 範圍  這只是顯示時的處理  不代表多項式運算已經有完整的溢位保護

---

### 6 可用空間串列 `AvailableList<T>` 加分項

回收串列和多項式的環狀串列不同  它的最後一個節點是指向 nullptr  主要是先把用不到的節點留起來  下次需要時可以直接拿來用

##### `AvailableList()` 建構子

將 avail 設成 nullptr  created  reused  returned 都設成 0  因為剛開始沒有回收過的節點  也還沒有配置過任何節點

##### `GetNode(T data)` 取得節點

如果 avail 是 nullptr  就只能使用 new 建立新節點  並將 created 加一

如果 avail 裡面有節點  就不需要 new

```cpp
newNode = avail;
avail = avail->link;
newNode->data = data;
newNode->link = nullptr;
reused++;
```

先記下 avail 的第一個節點  再將 avail 往下一格移動  拿到的節點原本可能存著其他多項式的資料  所以要更新 data  也要把舊的 link 斷開  最後再交給 Chain 接到環狀串列裡面

##### `RetNode(ChainNode<T>* temp)` 回收單一節點

```cpp
temp->link = avail;
avail = temp;
returned++;
```

先讓 temp 指向原本回收串列的第一個節點  再讓 avail 指向 temp  就把這個節點放到回收串列最前面了  並將回收次數加一

##### `RetList(ChainNode<T>* first  ChainNode<T>* last  int n)` 回收整條串列

```cpp
last->link = avail;
avail = first;
returned += n;
```

因為 Chain 已經知道頭尾節點的位置  所以不用一個一個回收  直接把最後一個節點原本指回頭節點的 link 改成指向舊的 avail  再讓 avail 指向整串要回收的第一個節點

這樣整條環狀串列就被接進回收串列了  只要修改固定數量的指標  時間複雜度是 O(1)  n 是實際要回收的節點數量  如果包含頭節點就要多算一個

例如回收前 avail 已經有一個舊節點  整串回收後就會變成下面的樣子

```text
回收前
Header -> A -> B -> Header
avail -> 舊節點 -> nullptr

回收後
avail -> Header -> A -> B -> 舊節點 -> nullptr
```

##### `NewCount()`  `ReuseCount()` 與 `ReturnCount()`

三個函式分別回傳累計新配置次數  重複使用次數和回收次數  不是目前有多少節點正在使用  同一個節點可以被回收及重複使用很多次  所以累計次數可能大於實際配置的節點數量

##### `~AvailableList()` 析構函式

```cpp
while (avail != nullptr) {
    ChainNode<T>* temp = avail;
    avail = avail->link;
    delete temp;
}
```

到最後確定回收串列不會再使用時  才真正逐一釋放節點  一定要先把 avail 往下一格移動再 delete temp  不然就不能再透過被刪掉的節點取得下一個節點的位址

另外將回收物件的拷貝建構子和賦值運算子放在 private 而且不實作  避免不同回收物件共用同一批節點後重複釋放

##### 回收串列的優缺點

這種方式可以減少反覆 new 和 delete 的次數  但回收只是把節點留下來給下次用  並不是真的釋放記憶體  如果曾經用過很多節點  即使後來只剩少數項  回收串列仍然會留著之前的節點  最後要等 AvailableList 解構才真正釋放

##### 不使用 static 的共用方式

```cpp
AvailableList<Term<int>> available;
Polynomial<int> a(available), b(available);
```

原本有考慮使用 static  但自己對 static 還沒有很熟悉  所以選擇在 main 先建立一個 AvailableList  再將它傳給每個 Polynomial  內部 Chain 透過參考成員使用這份物件  運算結果也會透過 Pool 取得同一份回收串列

宣告的順序很重要  區域物件會按照宣告的相反順序解構  所以 available 要最先宣告  讓所有多項式都先把節點還回去  最後 available 才能安全釋放節點

---

#### 效能分析

以下假設 A 有 m 項  B 有 n 項  單一串列分析時以 n 表示資料節點數  k 為乘法過程中結果串列最多的非零項數  r 為回收串列中的節點數

##### 環狀鏈結串列 Chain 與 AvailableList

| 函式名稱 | 時間複雜度 | 原因說明 |
| --- | --- | --- |
| Chain 建構子 | $O(1)$ | 取得一個頭節點並讓它指回自己 |
| InsertBack | $O(1)$ | 使用 last 直接接上新節點 |
| Insert | $O(n)$ | 從 first 走到指定位置再插入 |
| Delete | $O(n)$ | 從 first 找到要刪除的節點前一格再回收 |
| Clear | $O(1)$ | 利用頭尾指標一次回收所有資料節點 |
| ~Chain | $O(1)$ | 將整條串列連同頭節點接到 avail |
| Begin / End | $O(1)$ | 直接回傳第一筆資料位置和頭節點位置 |
| GetNode | $O(1)$ | 從 avail 取一個節點  沒有才 new |
| RetNode / RetList | $O(1)$ | 修改指標將節點接回回收串列 |
| ~AvailableList | $O(r)$ | 程式結束時逐一 delete 回收串列中的節點 |

| 項目 | 空間複雜度 | 原因說明 |
| --- | --- | --- |
| 單一多項式 | $O(n+1)$ | n 個資料節點和一個頭節點 |
| AvailableList | $O(r)$ | 保留 r 個之前回收的節點供之後使用 |
| InsertBack / Insert / Delete / Clear | $O(1)$ | 只需要固定數量的額外變數和指標  不計新存入的資料節點 |
| ChainIterator | $O(1)$ | 只需要 current 記錄目前的位置 |

##### 多項式 Polynomial

| 函式名稱 | 時間複雜度 | 原因說明 |
| --- | --- | --- |
| Polynomial 建構子 | $O(1)$ | 建立一條空的環狀串列 |
| Copy Constructor | $O(n)$ | 一項一項複製來源串列 |
| operator= | $O(n)$ | 清空舊資料再複製來源串列 |
| ~Polynomial | $O(1)$ | 由 Chain 的析構函式整串回收 |
| InsertTerm | $O(n)$ | 找到指數相同或適合插入的位置 |
| operator+ | $O(m+n)$ | 兩個 Iterator 同時走訪並將結果接到尾端 |
| operator- | $O(m+n)$ | 和加法一樣  B 的剩餘項記得變號 |
| operator* | $O(mn(k+1))$ | 兩層迴圈配對 m 乘 n 次  每次 InsertTerm 最多走訪 k 項 |
| Evaluate | $O(n)$ | 走訪所有項並使用 pow 計算  此處將單次 pow 視為常數時間 |
| operator>> | $O(n^2)$ | 每讀一項就找適合的位置並合併  最差需要反覆走訪串列 |
| operator<< / Display | $O(n)$ | 將每個資料節點走訪一次 |

| 函式名稱 | 額外空間複雜度 | 原因說明 |
| --- | --- | --- |
| Copy Constructor / operator= | $O(n)$ | 複製來源的 n 個資料節點 |
| operator+ / operator- | $O(m+n)$ | 結果最多有 m 加 n 項 |
| operator* | $O(mn)$ | 結果最多有 m 乘 n 項 |
| operator>> | $O(n)$ | 使用暫時多項式接收資料 |
| Evaluate / operator<< / Display | $O(1)$ | 只用固定數量的變數及 Iterator |

以上空間分析包含各函式建立的結果或副本  不計入共用回收串列原本保留的節點  實際配置的記憶體可能多於目前正在使用的節點

---

#### 測試與驗證

使用 g++ 14.2 的 C++11 模式重新編譯最新版程式  沒有編譯警告  以下為五組實際執行的測資與主要輸出  省略重複的提示文字

##### 測試一 一般加減乘法

```text
3 3 2 2 1 1 0
2 2 1 4 0
2
```

```text
A(x) = 3x^2 + 2x + 1
B(x) = 2x + 4
A + B = 3x^2 + 4x + 5
A - B = 3x^2 - 3
A * B = 6x^3 + 16x^2 + 10x + 4
A(2) = 17
B(2) = 8
```

##### 測試二 指數亂序輸入

```text
2 4 5 6 7
1 3 1
2
```

```text
A(x) = 6x^7 + 4x^5
B(x) = 3x
A + B = 6x^7 + 4x^5 + 3x
A - B = 6x^7 + 4x^5 - 3x
A * B = 18x^8 + 12x^6
A(2) = 896
B(2) = 6
```

##### 測試三 同類項抵消及空多項式

```text
3 2 3 -2 3 0 0
0
1
```

```text
A(x) = 0
B(x) = 0
A + B = 0
A - B = 0
A - A = 0
A * B = 0
A(1) = 0
B(1) = 0
```

##### 測試四 乘法產生同類項

```text
2 1 1 1 0
2 1 1 1 0
0.5
```

```text
A + B = 2x + 2
A - B = 0
A * B = x^2 + 2x + 1
A(0.5) = 1.5
B(0.5) = 1.5
```

##### 測試五 負數係數及小數求值

```text
2 -3 2 1 0
2 2 1 -1 0
0.5
```

```text
A(x) = -3x^2 + 1
B(x) = 2x - 1
A + B = -3x^2 + 2x
A - B = -3x^2 - 2x + 2
A * B = -6x^3 + 3x^2 + 2x - 1
A(0.5) = 0.25
B(0.5) = 0
```

##### 拷貝及節點回收測試

以測試一為例  修改 C 後 A 沒有跟著改變  C 賦值為 B 後再執行 C = C  資料仍然保持不變

```text
建立 C(A) 後 C = 3x^2 + 2x + 1
C 加上 1 後 C = 3x^2 + 2x + 2
原本的 A = 3x^2 + 2x + 1
C = B 後 C = 2x + 4
C = C 後 C = 2x + 4
建立暫時的 D = 3x^2 + 5
D 解構後 回收了 3 個節點
接著建立 E = 2x + 1
重新使用的節點數 3
另外 new 的節點數 0
```

D 有兩個資料節點和一個頭節點  所以解構後回收 3 個節點  E 建立時重新使用 3 個節點而沒有重新配置  五組測試皆得到相同的回收數量

##### 輸出運算子獨立測試

主程式為了讓畫面好閱讀  使用 Display 而不是直接使用數字格式的 operator<<  因此另外建立測試程式呼叫 cout << a  並確認零多項式也能正常輸出

```text
2 3 2 5 0
0
```

這個結果分別代表 3x^2 + 5 和零多項式  此測試沒有修改原本的 main

##### 結論與心得

這次比較有意思的地方是原本的鏈結串列最後會指向 nullptr  現在改成指回頭節點  所以判斷走訪結束的方式也要跟著改  使用 Iterator 之後多項式運算就不用一直操作 link

一開始有遇到 Dev-C++ 中文字串的編譯錯誤  後來將成功改為 Success  另外舊版編譯器在 template 裡面判斷指數大小時也出現錯誤  所以在比較指數時加上括號

這次把不熟悉的 static 和例外處理拿掉  改成自己比較能理解的參考與一般判斷式  回收節點的部分也能透過測試看出有沒有真的重複使用

目前仍需要輸入項數和係數指數  不能直接輸入數學算式  也沒有額外處理整數溢位  所以係數及運算過程中的數值都需要在 int 的範圍內  這些是目前版本的限制

