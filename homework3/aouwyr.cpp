#include <iostream>
#include <cmath>
using namespace std;

// 向前宣告 下面的類別會互相用到 先告訴編譯器有這些類別
template<class T> class Chain;
template<class T> class ChainIterator;
template<class T> class AvailableList;
template<class T> class Polynomial;
template<class T> istream& operator>>(istream& is, Polynomial<T>& x);
template<class T> ostream& operator<<(ostream& os, const Polynomial<T>& x);

// 1 ChainNode
// data 可以是 int 也可以是儲存係數與指數的 Term
template<class T>
class ChainNode {
private:
    T data; // 節點存的資料
    ChainNode<T>* link; // 指向下一個節點

    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class AvailableList<T>;
public:
    ChainNode(T data = T(), ChainNode<T>* link = nullptr);
};

// 2 Chain
// first 指向頭節點 last 指向最後一個節點
// 空串列時 first == last 且 first->link == first
template<class T>
class Chain {
private:
    ChainNode<T>* first; // 頭節點 不存多項式的項
    ChainNode<T>* last; // 最後一個節點
    int size; // 有幾個資料節點 不算頭節點
    AvailableList<T>& available; // 用 main 裡的回收串列 不是自己再建一份
public:
    typedef ChainIterator<T> iterator;

    Chain(AvailableList<T>& available);
    Chain(const Chain<T>& a);
    Chain<T>& operator=(const Chain<T>& a);
    ~Chain();
    bool IE() const;
    int Size() const;
    void InsertBack(T data);
    void Insert(int index, T data);
    void Delete(int index);
    void Set(iterator current, T data);
    void Clear();
    iterator Begin() const;
    iterator End() const;
    AvailableList<T>& Pool() const;
};

// 3 ChainIterator
// current 記錄目前走訪的節點 不需要知道串列內部如何連接
template<class T>
class ChainIterator {
private:
    ChainNode<T>* current; // 目前走到哪一個節點
    friend class Chain<T>;
public:
    ChainIterator(ChainNode<T>* current = nullptr);
    const T& operator*() const;
    const T* operator->() const;
    ChainIterator<T>& operator++();
    bool operator==(const ChainIterator<T>& a) const;
    bool operator!=(const ChainIterator<T>& a) const;
};

// 4 Polynomial
// 一項多項式 = 係數 coef 與指數 exp
// 例如 3x^2 在 ChainNode 裡是 data=(3,2) 再加上一個 link
template<class T>
class Term {
private:
    T coef; // 係數
    int exp; // 指數 例如 3x^2 的指數是 2
    friend class Polynomial<T>;
public:
    Term(T coef = 0, int exp = 0);
    T Coef() const;
    int Exp() const;
};

template<class T>
class Polynomial {
private:
    Chain<Term<T>> poly;
    typedef typename Chain<Term<T>>::iterator iterator;
public:
    Polynomial(AvailableList<Term<T>>& available);
    Polynomial(const Polynomial<T>& a);
    const Polynomial<T>& operator=(const Polynomial<T>& a);
    ~Polynomial();

    friend istream& operator>> <T>(istream& is, Polynomial<T>& x);
    friend ostream& operator<< <T>(ostream& os, const Polynomial<T>& x);

    void InsertTerm(T coef, int exp);
    Polynomial<T> operator+(const Polynomial<T>& b) const;
    Polynomial<T> operator-(const Polynomial<T>& b) const;
    Polynomial<T> operator*(const Polynomial<T>& b) const;
    float Evaluate(float x) const;
    void Display() const;
};

// 5 AvailableList 加分
// 回收串列本身不是環狀串列 最後一個節點指向 nullptr
// 這裡只統計累計配置 回收與重複使用次數 不顯示目前節點數量
template<class T>
class AvailableList {
private:
    ChainNode<T>* avail; // 目前可以拿來重複使用的第一個節點
    long long created; // new 過幾個節點
    long long reused; // 從 avail 拿過幾個節點
    long long returned; // 一共還回去幾個節點
    // 不讓回收串列被複製 避免兩份串列指向同一批節點
    AvailableList(const AvailableList<T>& a);
    AvailableList<T>& operator=(const AvailableList<T>& a);
public:
    AvailableList();
    ~AvailableList();
    ChainNode<T>* GetNode(T data = T());
    void RetNode(ChainNode<T>* temp);
    void RetList(ChainNode<T>* first, ChainNode<T>* last, int n);
    long long NewCount() const;
    long long ReuseCount() const;
    long long ReturnCount() const;
};

// 上面是宣告 下面才開始寫每個函式要做什麼

// ChainNode 實作
template<class T>
ChainNode<T>::ChainNode(T data, ChainNode<T>* link) {
    this->data = data;
    this->link = link;
}

// AvailableList 實作
template<class T>
AvailableList<T>::AvailableList() {
    avail = nullptr;
    created = 0;
    reused = 0;
    returned = 0;
}

template<class T>
ChainNode<T>* AvailableList<T>::GetNode(T data) {
    ChainNode<T>* newNode;
    if (avail == nullptr) {
        // 如果沒有舊節點可以用 才 new 一個新的
        newNode = new ChainNode<T>(data);
        created++;
    } else {
        // 先拿 avail 第一個節點 再讓 avail 往下一格走
        newNode = avail;
        avail = avail->link;
        newNode->data = data; // 舊節點裡的資料要換掉
        newNode->link = nullptr; // 先斷開原本的連結
        reused++;
    }
    return newNode;
}

template<class T>
void AvailableList<T>::RetNode(ChainNode<T>* temp) {
    // 這個節點先不 delete 把它接到 avail 的最前面 下次還能用
    temp->link = avail;
    avail = temp;
    returned++;
}

template<class T>
void AvailableList<T>::RetList(ChainNode<T>* first, ChainNode<T>* last, int n) {
    // 頭尾都知道了 直接把整串接到 avail 不用一個一個找 O(1)
    last->link = avail; // 尾巴不再指回頭節點 改接到舊的 avail
    avail = first; // 整串的第一個節點變成新的 avail
    returned += n;
}

template<class T>
AvailableList<T>::~AvailableList() {
    // 回收串列自己解構時 才把留著的節點一個一個 delete
    while (avail != nullptr) {
        ChainNode<T>* temp = avail;
        avail = avail->link;
        delete temp;
    }
}

template<class T>
long long AvailableList<T>::NewCount() const { return created; }
template<class T>
long long AvailableList<T>::ReuseCount() const { return reused; }
template<class T>
long long AvailableList<T>::ReturnCount() const { return returned; }

// Chain 實作
// available a 是讓這條 Chain 使用傳進來的回收串列 不會再複製一份
template<class T>
Chain<T>::Chain(AvailableList<T>& a) : available(a) {
    first = available.GetNode(); // 先拿一個節點當頭節點
    last = first; // 還沒有資料 所以尾巴也是頭節點
    first->link = first; // 空的環狀串列先指回自己
    size = 0;
}

template<class T>
Chain<T>::Chain(const Chain<T>& a) : available(a.available) {
    // 回收串列可以共用 但多項式自己的節點不能共用
    first = available.GetNode(); // 先拿一個節點當頭節點
    last = first; // 還沒有資料 所以尾巴也是頭節點
    first->link = first; // 空的環狀串列先指回自己
    size = 0;
    // 從 a 的第一筆資料開始 一項一項複製到自己的串列
    ChainNode<T>* current = a.first->link;
    while (current != a.first) {
        InsertBack(current->data);
        current = current->link;
    }
}

template<class T>
Chain<T>& Chain<T>::operator=(const Chain<T>& a) {
    // 如果是自己等於自己就直接回傳 不然 Clear 會把自己清空
    if (this == &a) return *this;
    Clear();
    ChainNode<T>* current = a.first->link;
    while (current != a.first) {
        InsertBack(current->data);
        current = current->link;
    }
    return *this;
}

template<class T>
Chain<T>::~Chain() {
    // 整條還回去 頭節點也要算進去 所以是 size+1
    available.RetList(first, last, size + 1);
}

template<class T>
bool Chain<T>::IE() const { return first == last; }
template<class T>
int Chain<T>::Size() const { return size; }

template<class T>
void Chain<T>::InsertBack(T data) {
    ChainNode<T>* newNode = available.GetNode(data);
    newNode->link = first; // 新節點的尾巴指回頭節點
    last->link = newNode; // 原本的尾巴接上新節點
    last = newNode; // 更新尾巴的位置
    size++;
}

template<class T>
void Chain<T>::Insert(int index, T data) {
    if (index < 0 || index > size) return;
    if (index == size) {
        InsertBack(data);
        return;
    }
    // 從頭節點開始走 current 要停在插入位置的前一格
    ChainNode<T>* current = first;
    for (int i = 0; i < index; i++) {
        current = current->link;
    }
    ChainNode<T>* newNode = available.GetNode(data);
    newNode->link = current->link; // 先接後面 才不會找不到後面的節點
    current->link = newNode; // 再把前面接上新節點
    size++;
}

template<class T>
void Chain<T>::Delete(int index) {
    if (index < 0 || index >= size) return;
    ChainNode<T>* current = first;
    for (int i = 0; i < index; i++) {
        current = current->link;
    }
    ChainNode<T>* temp = current->link; // 先記下要刪掉的節點
    current->link = temp->link; // 讓前面的節點跳過 temp
    // 如果刪的是最後一個 last 就要往前移
    if (temp == last) last = current;
    available.RetNode(temp);
    size--;
}

template<class T>
void Chain<T>::Set(typename Chain<T>::iterator current, T data) {
    // Iterator 只能讀資料 所以在 Chain 裡面改它的 data
    // current 必須是這條串列裡的資料節點
    if (current.current == nullptr) return;
    if (current.current == first) return;
    current.current->data = data;
}

template<class T>
void Chain<T>::Clear() {
    // 只清掉資料 頭節點留著 下次可以繼續插入
    if (!IE()) available.RetList(first->link, last, size);
    first->link = first;
    last = first;
    size = 0;
}

template<class T>
typename Chain<T>::iterator Chain<T>::Begin() const {
    return iterator(first->link);
}

template<class T>
typename Chain<T>::iterator Chain<T>::End() const {
    // 走回頭節點就是走完一圈了 不是走到 nullptr
    return iterator(first);
}

// 加減乘要建立新的多項式時 就用這個函式拿到同一份 available
template<class T>
AvailableList<T>& Chain<T>::Pool() const {
    return available;
}

// ChainIterator 實作
template<class T>
ChainIterator<T>::ChainIterator(ChainNode<T>* current) {
    this->current = current;
}

template<class T>
const T& ChainIterator<T>::operator*() const { return current->data; }
template<class T>
const T* ChainIterator<T>::operator->() const { return &current->data; }
template<class T>
ChainIterator<T>& ChainIterator<T>::operator++() {
    current = current->link; // ++ 就是往下一個節點移動
    return *this;
}

template<class T>
bool ChainIterator<T>::operator==(const ChainIterator<T>& a) const {
    return current == a.current;
}

template<class T>
bool ChainIterator<T>::operator!=(const ChainIterator<T>& a) const {
    return current != a.current;
}

// Term 實作
template<class T>
Term<T>::Term(T coef, int exp) {
    this->coef = coef;
    this->exp = exp;
}

template<class T>
T Term<T>::Coef() const { return coef; }
template<class T>
int Term<T>::Exp() const { return exp; }

// Polynomial 實作
template<class T>
Polynomial<T>::Polynomial(AvailableList<Term<T>>& available) : poly(available) {}

template<class T>
Polynomial<T>::Polynomial(const Polynomial<T>& a) : poly(a.poly) {
    // poly(a.poly) 會呼叫 Chain 的拷貝建構子 不是直接複製指標
}

template<class T>
const Polynomial<T>& Polynomial<T>::operator=(const Polynomial<T>& a) {
    if (this == &a) return *this;
    poly = a.poly;
    return *this;
}

template<class T>
Polynomial<T>::~Polynomial() {
    // 這裡不用再寫 delete poly 自己的析構函式會把整條串列還回去
}

template<class T>
void Polynomial<T>::InsertTerm(T coef, int exp) {
    if (coef == 0) return;
    iterator current = poly.Begin();
    int index = 0;
    while (current != poly.End()) {
        if (current->exp == exp) {
            // 找到同類項就直接加係數 加完是 0 就不要留這一項
            T sum = current->coef + coef;
            if (sum == 0) poly.Delete(index);
            else poly.Set(current, Term<T>(sum, exp));
            return;
        }
        if ((current->exp) < exp) break;
        ++current;
        index++;
    }
    // 找到比 exp 小的項了 新的項要插在它前面
    poly.Insert(index, Term<T>(coef, exp));
}

// a 先讀項數 再讀每一項的係數和指數
// 不用先自己排序 InsertTerm 會找到該項的位置 也會合併同類項
template<class T>
istream& operator>>(istream& is, Polynomial<T>& x) {
    int n;
    is >> n;
    if (is.fail()) return is;
    while (n < 0) {
        cout << "項數不能是負數 請重新輸入項數 ";
        is >> n;
        if (is.fail()) return is;
    }

    // 先用 temp 接資料 全部讀完再交給 x 避免輸入到一半就把原本資料清掉
    Polynomial<T> temp(x.poly.Pool());
    for (int i = 0; i < n; i++) {
        T coef;
        int exp;
        is >> coef >> exp;
        if (is.fail()) return is;
        while (exp < 0) {
            cout << "指數不能是負數 請重輸這一組係數和指數 ";
            is >> coef >> exp;
            if (is.fail()) return is;
        }
        temp.InsertTerm(coef, exp);
    }
    x = temp;
    return is;
}

// b 老師指定的格式 先印項數 再印每項的係數和指數
template<class T>
ostream& operator<<(ostream& os, const Polynomial<T>& x) {
    os << x.poly.Size();
    typename Chain<Term<T>>::iterator current = x.poly.Begin();
    while (current != x.poly.End()) {
        os << " " << current->Coef() << " " << current->Exp();
        ++current;
    }
    return os;
}

// f 加法 A B 各用一個 iterator 走 哪個指數大就先放哪一項
// 一樣大的指數就把係數相加 最後再把還沒走完的項接上去 O(m+n)
template<class T>
Polynomial<T> Polynomial<T>::operator+(const Polynomial<T>& b) const {
    Polynomial<T> result(poly.Pool());
    iterator aHere = poly.Begin();
    iterator bHere = b.poly.Begin();
    while (aHere != poly.End() && bHere != b.poly.End()) {
        if (aHere->exp > bHere->exp) {
            result.poly.InsertBack(*aHere);
            ++aHere;
        } else if ((aHere->exp) < (bHere->exp)) {
            result.poly.InsertBack(*bHere);
            ++bHere;
        } else {
            T coef = aHere->coef + bHere->coef;
            if (coef != 0) result.poly.InsertBack(Term<T>(coef, aHere->exp));
            ++aHere;
            ++bHere;
        }
    }
    // 其中一邊走完後 另一邊剩下的項照順序接上去
    while (aHere != poly.End()) {
        result.poly.InsertBack(*aHere);
        ++aHere;
    }
    while (bHere != b.poly.End()) {
        result.poly.InsertBack(*bHere);
        ++bHere;
    }
    return result;
}

// g 減法跟加法差不多 只是 B 的項要變號 同指數時做係數相減
template<class T>
Polynomial<T> Polynomial<T>::operator-(const Polynomial<T>& b) const {
    Polynomial<T> result(poly.Pool());
    iterator aHere = poly.Begin();
    iterator bHere = b.poly.Begin();
    while (aHere != poly.End() && bHere != b.poly.End()) {
        if (aHere->exp > bHere->exp) {
            result.poly.InsertBack(*aHere);
            ++aHere;
        } else if ((aHere->exp) < (bHere->exp)) {
            T coef = -bHere->coef;
            result.poly.InsertBack(Term<T>(coef, bHere->exp));
            ++bHere;
        } else {
            T coef = aHere->coef - bHere->coef;
            if (coef != 0) result.poly.InsertBack(Term<T>(coef, aHere->exp));
            ++aHere;
            ++bHere;
        }
    }
    // 其中一邊走完後 另一邊剩下的項照順序接上去
    while (aHere != poly.End()) {
        result.poly.InsertBack(*aHere);
        ++aHere;
    }
    while (bHere != b.poly.End()) {
        T coef = -bHere->coef;
        result.poly.InsertBack(Term<T>(coef, bHere->exp));
        ++bHere;
    }
    return result;
}

// h 兩個 while 讓 A 的每一項都跟 B 的每一項配對
// 係數相乘 指數相加 InsertTerm 負責把相同指數的項合併起來
template<class T>
Polynomial<T> Polynomial<T>::operator*(const Polynomial<T>& b) const {
    Polynomial<T> result(poly.Pool());
    iterator aHere = poly.Begin();
    while (aHere != poly.End()) {
        iterator bHere = b.poly.Begin();
        while (bHere != b.poly.End()) {
            T coef = aHere->coef * bHere->coef;
            int exp = aHere->exp + bHere->exp;
            result.InsertTerm(coef, exp);
            ++bHere;
        }
        ++aHere;
    }
    return result;
}

// i 把 x 代入每一項 pow 算次方 再把每項的值加起來
template<class T>
float Polynomial<T>::Evaluate(float x) const {
    float result = 0;
    iterator current = poly.Begin();
    while (current != poly.End()) {
        result += current->coef * pow(x, current->exp);
        ++current;
    }
    return result;
}

// 這個函式是給畫面看的 把資料印成平常寫的數學算式
template<class T>
void Polynomial<T>::Display() const {
    if (poly.IE()) {
        cout << 0;
        return;
    }
    bool first = true;
    iterator current = poly.Begin();
    while (current != poly.End()) {
        long long coef = current->coef;
        int exp = current->exp;
        if (coef < 0) {
            if (first) cout << "-";
            else cout << " - ";
            coef = -coef;
        } else if (!first) {
            cout << " + ";
        }
        // 像 1x^2 直接印 x^2 但如果只有常數 1 就不能省略
        if (coef != 1 || exp == 0) cout << coef;
        if (exp > 0) cout << "x";
        if (exp > 1) cout << "^" << exp;
        first = false;
        ++current;
    }
}

// 主程式
int main() {
    // 先建回收串列 A B 和後面算出來的多項式都用同一個 available
    // available 要比其他多項式晚解構 所以要最先宣告
    AvailableList<Term<int>> available;
    Polynomial<int> a(available), b(available);

    cout << " 環狀鏈結串列多項式 " << endl;
    cout << "輸入方式 先輸入項數 再輸入每一項的係數和指數" << endl;
    cout << "例如 2 4 5 6 7 代表 4x^5 + 6x^7" << endl;
    cout << "不用按照指數大小輸入 程式會自動排序和合併 先把規矩立住這樣才不燒心 不然還要判斷比大小" << endl;

    // a 測試 cin 能不能把資料存進多項式
    cout << "\n a 輸入多項式" << endl;
    cout << "請輸入 A ";
    cin >> a;
    if (cin.fail()) {
        cout << "請輸入數字 重新執行程式再試一次 " << endl;
        return 0;
    }
    cout << "請輸入 B ";
    cin >> b;
    if (cin.fail()) {
        cout << "請輸入數字 重新執行程式再試一次 " << endl;
        return 0;
    }

    // b Display 印的是平常看到的算式 << 則保留作業指定的數字格式
    cout << "\n b 顯示多項式" << endl;
    cout << "A(x) = ";
    a.Display();
    cout << endl;
    cout << "B(x) = ";
    b.Display();
    cout << endl;

    // c C 在宣告時就複製 A 這時用到的是拷貝建構子
    cout << "\n c 拷貝建構子測試" << endl;
    Polynomial<int> c(a);
    cout << "建立 C(A) 後 C = ";
    c.Display();
    cout << endl;
    // 改 C 的常數項 再看 A 有沒有跟著改變
    c.InsertTerm(1, 0);
    cout << "C 加上 1 後 C = ";
    c.Display();
    cout << endl;
    cout << "原本的 A = ";
    a.Display();
    cout << endl;

    // d C 已經存在了 這次 C = B 用的是賦值運算子
    cout << "\n d 賦值運算子測試" << endl;
    c = b;
    cout << "C = B 後 C = ";
    c.Display();
    cout << endl;
    c = c; // 測試自己賦值給自己 原本的資料不能不見
    cout << "C = C 後 C = ";
    c.Display();
    cout << endl;

    // e D 離開大括號時會自己解構 將節點還給 available
    cout << "\n e 析構函式與 Available Lists 測試" << endl;
    long long returned;
    {
        Polynomial<int> d(available);
        d.InsertTerm(3, 2);
        d.InsertTerm(5, 0);
        cout << "建立暫時的 D = ";
        d.Display();
        cout << endl;
        returned = available.ReturnCount(); // 記下解構前已回收的次數
    }
    cout << "D 解構後 回收了 " << available.ReturnCount() - returned << " 個節點 " << endl;
    // 剛才還回去的節點可以拿來建立 E 不需要再 new
    long long created = available.NewCount();
    long long reused = available.ReuseCount();
    {
        Polynomial<int> e(available);
        e.InsertTerm(2, 1);
        e.InsertTerm(1, 0);
        cout << "接著建立 E = ";
        e.Display();
        cout << endl;
        cout << "重新使用的節點數 " << available.ReuseCount() - reused << endl;
        cout << "另外 new 的節點數 " << available.NewCount() - created << endl;
    }
    cout << "預期回收和重新使用各 3 個節點 包含頭節點 另外 new 0 個 " << endl;

    // f 測試加法
    cout << "\n f 多項式加法" << endl;
    Polynomial<int> sum = a + b;
    cout << "A + B = ";
    sum.Display();
    cout << endl;

    // g 除了 A-B 也測試 A-A 確認同類項抵消後會變成 0
    cout << "\n g 多項式減法" << endl;
    Polynomial<int> diff = a - b;
    cout << "A - B = ";
    diff.Display();
    cout << endl;
    Polynomial<int> zero = a - a;
    cout << "A - A = ";
    zero.Display();
    cout << endl;

    // h 測試乘法
    cout << "\n h 多項式乘法" << endl;
    Polynomial<int> mult = a * b;
    cout << "A * B = ";
    mult.Display();
    cout << endl;

    // i 讓使用者決定 x 再分別代入 A 和 B
    cout << "\n i 多項式代入求值" << endl;
    float x;
    cout << "請輸入要代入的 x ";
    cin >> x;
    if (cin.fail()) {
        cout << "請輸入數字 重新執行程式再試一次 " << endl;
        return 0;
    }
    cout << "A(" << x << ") = " << a.Evaluate(x) << endl;
    cout << "B(" << x << ") = " << b.Evaluate(x) << endl;
    return 0;
}
