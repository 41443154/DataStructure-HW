#include <algorithm>
#include <iostream>
using namespace std;

struct Triple { int row, col; long long value; };
class Matrix;
class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    MatrixNode *down, *right;
    bool head;
    union {
        MatrixNode* next;
        Triple triple;
    };
    MatrixNode(bool, Triple*);
};

MatrixNode::MatrixNode(bool b, Triple* t) {
    head = b;
    if (b) { right = down = next = this; }
    else { triple = *t; right = down = this; }
}

class Matrix {
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    static MatrixNode* av;
    MatrixNode* headnode;
    void Copy(const Matrix& a);
    Matrix AddorSub(const Matrix& b, int sign) const;
public:
    Matrix() : headnode(nullptr) {}
    Matrix(const Matrix& a);
    Matrix& operator=(const Matrix& b);
    Matrix operator+(const Matrix& b) const;
    Matrix operator-(const Matrix& b) const;
    Matrix operator*(const Matrix& b) const;
    Matrix Transpose() const;
    void PrintTriples(ostream& out) const;
    static void ReleaseAv();
    ~Matrix();
};

MatrixNode* Matrix::av = nullptr;
// 所有物件離開作用域後，由 main 統一釋放回收串列。
void Matrix::ReleaseAv() {
    while (av) {
        MatrixNode* p = av;
        av = av->right;
        delete p;
    }
}

// 切開列環，整串接到 av。欄環和列環共用節點，只回收一次。
Matrix::~Matrix() {

    if (!headnode) return;
    MatrixNode* x = headnode->right;
    headnode->right = av;
    av = headnode;
    while (x != headnode) {
        MatrixNode* y = x->right;
        x->right = av;
        av = y;
        x = x->next;
    }
    headnode = 0;
}
// 深層複製，重新建立每個節點。
void Matrix::Copy(const Matrix& b) {
    if (!b.headnode) {
        headnode = nullptr;
        return;
    }

    Triple s = b.headnode->triple;
    int p = max(s.row, s.col);

    headnode = new MatrixNode(false, &s);
    if (p == 0) {
        headnode->right = headnode;
        return;
    }

    MatrixNode** head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) {
        head[i] = new MatrixNode(true, nullptr);
    }

    int currentRow = 0;
    MatrixNode* last = head[0];
    MatrixNode* bRowHead = b.headnode->right;

    while (bRowHead != b.headnode) {
        MatrixNode* bCurr = bRowHead->right;
        while (bCurr != bRowHead) {
            Triple t = bCurr->triple;
            if (t.row > currentRow) {
                last->right = head[currentRow];
                currentRow = t.row;
                last = head[currentRow];
            }

            last = last->right = new MatrixNode(false, &t);
            head[t.col]->next = head[t.col]->next->down = last;

            bCurr = bCurr->right;
        }
        bRowHead = bRowHead->next;
    }

    last->right = head[currentRow];
    for (int i = 0; i < s.col; i++) {
        head[i]->next->down = head[i];
    }
    for (int i = 0; i < p - 1; i++) {
        head[i]->next = head[i + 1];
    }
    head[p - 1]->next = headnode;
    headnode->right = head[0];

    delete[] head;
}
Matrix::Matrix(const Matrix& a) :headnode(nullptr) {
    Copy(a);
}
// 同列依欄號合併，sign 為 1 時做加法，為 -1 時做減法。
Matrix Matrix::AddorSub(const Matrix& b, int sign) const {
    Matrix res;
    if (!headnode || !b.headnode) return res;
    if (headnode->triple.row != b.headnode->triple.row || headnode->triple.col != b.headnode->triple.col) {
        cout << "加減法需要相同的列數和欄數。";
        return res;
    }

    int rows = headnode->triple.row, cols = headnode->triple.col;
    int p = max(rows, cols);
    Triple dim = { rows,cols,0 };
    res.headnode = new MatrixNode(false, &dim);
    if (p == 0) { res.headnode->right = res.headnode; return res;}

    MatrixNode** head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) head[i] = new MatrixNode(true, nullptr);

    long long total = 0;
    MatrixNode* aRow = headnode->right, * bRow = b.headnode->right;

    for (int r = 0; r < rows; r++) {
        MatrixNode* last = head[r];
        MatrixNode* a = aRow->right, * b = bRow->right;

        while (a != aRow || b != bRow) {
            int col;
            long long val;

            int aCol = (a != aRow) ? a->triple.col : cols;
            int bCol = (b != bRow) ? b->triple.col : cols;

            if (aCol < bCol) {
                col = aCol;
                val = a->triple.value;
                a = a->right;
            }
            else if (aCol > bCol) {
                col = bCol;
                val = sign * b->triple.value;
                b = b->right;
            }
            else {
                col = aCol;
                val = a->triple.value + sign * b->triple.value;
                a = a->right;
                b = b->right;
            }

            if (val != 0) {
                Triple t = { r,col,val };
                last = last->right = new MatrixNode(false, &t);

                head[col]->next = head[col]->next->down = last;
                total++;
            }
        }

        last->right = head[r];

        aRow = aRow->next;
        bRow = bRow->next;
    }

    for (int i = 0; i < cols; i++) head[i]->next->down = head[i];
    for (int i = 0; i < p - 1; i++) head[i]->next = head[i + 1];
    head[p - 1]->next = res.headnode;
    res.headnode->right = head[0];
    res.headnode->triple.value = total;

    delete[] head;
    return res;
}

// 原矩陣的一欄就是轉置後的一列。
Matrix Matrix::Transpose() const {
    Matrix res;
    if (!headnode) return res;

    Triple s = { headnode->triple.col, headnode->triple.row, headnode->triple.value };
    int p = max(s.row, s.col);

    res.headnode = new MatrixNode(false, &s);
    if (p == 0) {
        res.headnode->right = res.headnode;
        return res;
    }

    MatrixNode** head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) {
        head[i] = new MatrixNode(true, nullptr);
    }

    MatrixNode* aColHead = headnode->right;
    for (int c = 0; c < headnode->triple.col; c++) {
        MatrixNode* last = head[c];
        MatrixNode* aCurr = aColHead->down;

        while (aCurr != aColHead) {

            Triple t = { aCurr->triple.col, aCurr->triple.row, aCurr->triple.value };

            last = last->right = new MatrixNode(false, &t);
            head[t.col]->next = head[t.col]->next->down = last;

            aCurr = aCurr->down;
        }

        last->right = head[c];
        aColHead = aColHead->next;
    }

    for (int i = 0; i < s.col; i++) {
        head[i]->next->down = head[i];
    }
    for (int i = 0; i < p - 1; i++) {
        head[i]->next = head[i + 1];
    }
    head[p - 1]->next = res.headnode;
    res.headnode->right = head[0];

    delete[] head;
    return res;
}

// 鍵盤以項數分隔 A、B，題目指定的檔案則讀到檔尾。
istream& operator>>(istream& is, Matrix& matrix) {
    Triple s = {};
    is >> s.row >> s.col;
    bool keyboard = (&is == &cin);
    long long count = 0;
    if (keyboard) is >> count;

    Matrix old;
    swap(old.headnode, matrix.headnode);
    matrix.headnode = new MatrixNode(false, &s);
    int p = max(s.row, s.col);
    if (p == 0) return is;

    MatrixNode** head = new MatrixNode*[p];
    for (int i = 0; i < p; ++i)
        head[i] = new MatrixNode(true, nullptr);

    int currentRow = 0;
    MatrixNode* last = head[0];
    // 建立期間，表頭的 next 暫時記錄該欄的最後一個節點。
    // 檔案以最後一筆三元組結束，ws 跳過行尾空白。
    while (keyboard ? s.value < count : (!is.eof() && (is >> ws).good())) {
        Triple t = {};
        is >> t.row >> t.col >> t.value;
        if (t.row > currentRow) {
            last->right = head[currentRow];
            currentRow = t.row;
            last = head[currentRow];
        }
        last = last->right = new MatrixNode(false, &t);
        head[t.col]->next = head[t.col]->next->down = last;
        ++s.value;
    }
    matrix.headnode->triple.value = s.value;
    last->right = head[currentRow];
    for (int i = 0; i < s.col; ++i)
        head[i]->next->down = head[i];

    // 各欄封環後，再以 next 串起所有表頭。
    for (int i = 0; i < p - 1; ++i)
        head[i]->next = head[i + 1];
    head[p - 1]->next = matrix.headnode;
    matrix.headnode->right = head[0];
    delete[] head;
    return is;
}

ostream& operator<<(ostream& os, const Matrix& m) {
    if (!m.headnode) return os << '\n';
    Triple s = m.headnode->triple;
    os << s.row << " x " << s.col << "  (非零項數 " << s.value << ")\n";
    MatrixNode* h = m.headnode->right;
    for (int r = 0; r < s.row; ++r) {
        MatrixNode* curr = h->right;
        for (int c = 0; c < s.col; ++c) {
            if (c) os << '\t';
            if (curr != h && curr->triple.col == c) {
                os << curr->triple.value;
                curr = curr->right;
            } else os << 0;
        }
        os << '\n';
        h = h->next;
    }
    return os;
}

void Matrix::PrintTriples(ostream& out) const {
    if (!headnode) return;
    out << headnode->triple.row << ' ' << headnode->triple.col << '\n';
    for (MatrixNode* h = headnode->right; h != headnode; h = h->next) {
        for (MatrixNode* p = h->right; p != h; p = p->right) {
            Triple t = p->triple;
            out << t.row << ' ' << t.col << ' ' << t.value << '\n';
        }
    }
}

Matrix& Matrix::operator=(const Matrix& b) {
    if (this == &b) return *this;
    Matrix temp(b);
    swap(headnode, temp.headnode);
    return *this;
}

Matrix Matrix::operator+(const Matrix& b) const {
    return AddorSub(b, 1);
}

Matrix Matrix::operator-(const Matrix& b) const {
    return AddorSub(b, -1);
}

// 沿 A 的 right 和 B 的 down 尋找相同的內積索引。
Matrix Matrix::operator*(const Matrix& b) const {
    Matrix res;

    if (!headnode || !b.headnode) return res;
    int aRows = headnode->triple.row;
    int aCols = headnode->triple.col;
    int bRows = b.headnode->triple.row;
    int bCols = b.headnode->triple.col;

    if (aCols != bRows) {
        cout << "A 的欄數必須等於 B 的列數。";
        return res;
    }

    int p = max(aRows, bCols);
    Triple dim = { aRows, bCols, 0 };
    res.headnode = new MatrixNode(false, &dim);
    if (p == 0) {
        res.headnode->right = res.headnode;
        return res;
    }

    MatrixNode** head = new MatrixNode*[p];
    for (int i = 0; i < p; i++) head[i] = new MatrixNode(true, nullptr);

    long long total = 0;
    MatrixNode* aRow = headnode->right;

    for (int r = 0; r < aRows; r++) {
        MatrixNode* last = head[r];
        MatrixNode* bCol = b.headnode->right;

        for (int c = 0; c < bCols; c++) {
            long long sum = 0;
            MatrixNode* aCurr = aRow->right;
            MatrixNode* bCurr = bCol->down;

            while (aCurr != aRow && bCurr != bCol) {
                if (aCurr->triple.col < bCurr->triple.row) {
                    aCurr = aCurr->right;
                }
                else if (aCurr->triple.col > bCurr->triple.row) {
                    bCurr = bCurr->down;
                }
                else {
                    sum += aCurr->triple.value * bCurr->triple.value;
                    aCurr = aCurr->right;
                    bCurr = bCurr->down;
                }
            }

            if (sum != 0) {
                Triple t = { r, c, sum };
                last = last->right = new MatrixNode(false, &t);
                head[c]->next = head[c]->next->down = last;
                total++;
            }

            bCol = bCol->next;
        }

        last->right = head[r];
        aRow = aRow->next;
    }

    for (int i = 0; i < bCols; i++) head[i]->next->down = head[i];
    for (int i = 0; i < p - 1; i++) head[i]->next = head[i + 1];
    head[p - 1]->next = res.headnode;
    res.headnode->right = head[0];
    res.headnode->triple.value = total;

    delete[] head;
    return res;
}

int main() {
    {
        Matrix A, B;
        cout << "第一行輸入列數、欄數、非零項數。\n";
        cout << "接著逐行輸入列座標、欄座標、數值，座標從 0 開始。\n";
        cout << "請輸入矩陣 A：\n";
        cin >> A;
        cout << "請輸入矩陣 B：\n";
        cin >> B;

        cout << "\n矩陣 A\n" << A;
        cout << "\n矩陣 B\n" << B;
        cout << "\nA + B\n";
        cout << (A + B);
        cout << "\nA - B\n";
        cout << (A - B);
        cout << "\nA * B\n";
        cout << (A * B);
        cout << "\nA 的轉置\n" << A.Transpose();
        cout << "\nB 的轉置\n" << B.Transpose();

        Matrix C(A), D;
        D = B;
        cout << "\n複製建構 Matrix C(A) 的結果\n" << C;
        cout << "\n指派 D = B 的結果\n" << D;
    }
    Matrix::ReleaseAv();
    return 0;
}
