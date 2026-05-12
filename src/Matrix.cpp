#include "Matrix.h" // Подключаем заголовочный файл с объявлениями классов и функций

#include <iostream> // Подключаем библиотеку для ввода и вывода в консоль
#include <stdexcept>  // Подключаем библиотеку для обработки исключений runtime_error
#include <algorithm> // Подключаем библиотеку для функций min, max
#include <cstring> // Подключаем библиотеку для функции strlen в mpq_to_string

using namespace std; // Позволяет писать cout, string, runtime_error без префикса std::

// ------------------------------------------------------------
// Вспомогательные функции для работы с mpq_t (GMP)
// ------------------------------------------------------------

// В GMP для mpq_t нет встроенных addmul/submul, реализуем их сами
void my_mpq_addmul(mpq_t rop, const mpq_t op1, const mpq_t op2) { // Функция выполняет rop += op1 * op2
    mpq_t temp; // Объявляем временную переменную для хранения результата умножения
    mpq_init(temp); // Инициализируем временную переменную GMP
    mpq_mul(temp, op1, op2); // Умножаем op1 на op2 и сохраняем в temp
    mpq_add(rop, rop, temp); // Прибавляем temp к текущему значению rop
    mpq_canonicalize(rop); // Приводим результат к каноническому виду (сокращаем дробь)
    mpq_clear(temp); // Очищаем память временной переменной
}

void my_mpq_submul(mpq_t rop, const mpq_t op1, const mpq_t op2) { // Функция выполняет rop -= op1 * op2
    mpq_t temp; // Объявляем временную переменную для хранения результата умножения
    mpq_init(temp); // Инициализируем временную переменную GMP
    mpq_mul(temp, op1, op2); // Умножаем op1 на op2 и сохраняем в temp
    mpq_sub(rop, rop, temp); // Вычитаем temp из текущего значения rop
    mpq_canonicalize(rop); // Приводим результат к каноническому виду
    mpq_clear(temp); // Очищаем память временной переменной
}

void mpq_set_si_safe(mpq_t rop, long num, long den) { // Безопасное целочисленное присваивание дроби
    if (den == 0) throw runtime_error("Ошибка: знаменатель не может быть 0."); // Проверяем деление на ноль
    mpq_set_si(rop, num, den); // Устанавливаем дробь через функцию GMP
    mpq_canonicalize(rop); // Приводим дробь к каноническому виду
}

void mpq_set_safe(mpq_t rop, const mpq_t op) { // Безопасное копирование дроби
    mpq_set(rop, op); // Копируем значение из op в rop
}

bool mpq_is_zero(const mpq_t op) { // Проверка дроби на равенство нулю
    return mpq_sgn(op) == 0; // Возвращаем true, если знак числа равен 0 (т.е. число равно 0)
}

int mpq_cmp_eq(const mpq_t op1, const mpq_t op2) { // Проверка двух дробей на равенство
    return mpq_cmp(op1, op2) == 0; // Возвращаем 1, если дроби равны (0==0), иначе 0
}

string mpq_to_string(const mpq_t op) { // Преобразование дроби GMP в строку
    char* str = mpq_get_str(nullptr, 10, op); // Получаем строковое представление в 10-й системе счисления
    if (!str) return "0"; // Если преобразование не удалось, возвращаем "0"
    string result(str); // Копируем строку C в std::string
    
    void (*free_func)(void *, size_t); // Объявляем указатель на функцию освобождения памяти GMP
    mp_get_memory_functions(nullptr, nullptr, &free_func); // Получаем указатель на free_func из GMP
    free_func(str, strlen(str) + 1); // Освобождаем память, выделенную mpq_get_str
    
    return result; // Возвращаем готовую строку
}

// ------------------------------------------------------------
// Реализация класса Vector
// ------------------------------------------------------------

void Vector::initElements() { // Инициализация всех элементов вектора
    for (size_t i = 0; i < size_; ++i) mpq_init(data_[i]); // Инициализируем каждый элемент как mpq_t
}

void Vector::clearElements() { // Очистка памяти всех элементов вектора
    if (data_) { // Проверяем, что данные существуют
        for (size_t i = 0; i < size_; ++i) mpq_clear(data_[i]); // Очищаем память каждого элемента GMP
    }
}

Vector::Vector() : size_(0), data_(nullptr) {} // Конструктор по умолчанию: пустой вектор

Vector::Vector(size_t size, const mpq_t& value) : size_(size) { // Конструктор вектора заданного размера
    if (size_ == 0) { // Проверяем, равен ли размер нулю
        data_ = nullptr; // Если размер 0, данные не выделяем
        return; // Завершаем конструктор
    }
    data_ = new mpq_t[size_]; // Выделяем динамический массив под элементы
    initElements(); // Инициализируем все элементы массива
    for (size_t i = 0; i < size_; i++) mpq_set(data_[i], value); // Заполняем массив переданным значением
}

Vector::Vector(const Vector& other) : size_(other.size_) { // Конструктор копирования
    if (size_ == 0) { // Проверяем, пустой ли копируемый вектор
        data_ = nullptr; // Если пустой, данные не выделяем
        return; // Завершаем конструктор
    }
    data_ = new mpq_t[size_]; // Выделяем память под копию
    initElements(); // Инициализируем элементы
    for (size_t i = 0; i < size_; i++) mpq_set(data_[i], other.data_[i]); // Копируем значения из other
}

Vector::Vector(Vector&& other) noexcept : size_(other.size_), data_(other.data_) { // Конструктор перемещения
    other.size_ = 0; // Обнуляем размер источника
    other.data_ = nullptr; // Обнуляем указатель источника
}

Vector& Vector::operator=(const Vector& other) { // Оператор копирующего присваивания
    if (this != &other) { // Проверяем на самоприсваивание
        clearElements(); // Очищаем старые элементы
        delete[] data_; // Освобождаем старую память
        size_ = other.size_; // Копируем размер
        if (size_ > 0) { // Если размер больше 0
            data_ = new mpq_t[size_]; // Выделяем новую память
            initElements(); // Инициализируем элементы
            for (size_t i = 0; i < size_; i++) mpq_set(data_[i], other.data_[i]); // Копируем данные
        } else { // Если размер 0
            data_ = nullptr; // Указатель делаем пустым
        } 
    }
    return *this; // Возвращаем ссылку на текущий объект
}

Vector& Vector::operator=(Vector&& other) noexcept { // Оператор перемещающего присваивания
    if (this != &other) { // Проверяем на самоприсваивание
        clearElements(); // Очищаем старые элементы
        delete[] data_; // Освобождаем старую память
        size_ = other.size_; // Забираем размер
        data_ = other.data_; // Забираем указатель на данные
        other.size_ = 0; // Обнуляем размер источника
        other.data_ = nullptr; // Обнуляем указатель источника
    }
    return *this; // Возвращаем ссылку на текущий объект
}

Vector::~Vector() { // Деструктор вектора
    clearElements(); // Очищаем память элементов GMP
    delete[] data_; // Освобождаем динамический массив
}

size_t Vector::size() const { return size_; } // Возвращает размер вектора
bool Vector::empty() const { return size_ == 0; } // Проверяет, пустой ли вектор
mpq_t& Vector::operator[](size_t index) { return data_[index]; } // Доступ к элементу по индексу (неконстантный)
const mpq_t& Vector::operator[](size_t index) const { return data_[index]; } // Доступ к элементу по индексу (константный)

// ------------------------------------------------------------
// Реализация класса Matrix
// ------------------------------------------------------------

void Matrix::initElements() { // Инициализация всех элементов матрицы
    for (size_t i = 0; i < rows_ * cols_; ++i) mpq_init(data_[i]); // Инициализируем каждый элемент как mpq_t
}

void Matrix::clearElements() { // Очистка памяти всех элементов матрицы
    if (data_) { // Проверяем, что данные существуют
        for (size_t i = 0; i < rows_ * cols_; ++i) mpq_clear(data_[i]); // Очищаем память каждого элемента GMP
    }
}

Matrix::Row::Row(mpq_t* row) : row_(row) {} // Конструктор обёртки строки
mpq_t& Matrix::Row::operator[](size_t j) { return row_[j]; } // Доступ к элементу строки по столбцу

Matrix::ConstRow::ConstRow(const mpq_t* row) : row_(row) {} // Конструктор константной обёртки строки
const mpq_t& Matrix::ConstRow::operator[](size_t j) const { return row_[j]; } // Константный доступ к элементу строки

Matrix::Matrix() : rows_(0), cols_(0), data_(nullptr) {} // Конструктор по умолчанию: пустая матрица

Matrix::Matrix(size_t rows, size_t cols, const mpq_t& value) : rows_(rows), cols_(cols) { // Конструктор матрицы заданного размера
    if (rows_ == 0 || cols_ == 0) { // Проверяем, есть ли хотя бы одна строка и столбец
        data_ = nullptr; // Если нет, данные не выделяем
        return; // Завершаем конструктор
    }
    data_ = new mpq_t[rows_ * cols_]; // Выделяем единый массив под все элементы
    initElements(); // Инициализируем все элементы
    for (size_t i = 0; i < rows_ * cols_; i++) mpq_set(data_[i], value); // Заполняем матрицу значением
}

Matrix::Matrix(const Matrix& other) : rows_(other.rows_), cols_(other.cols_) { // Конструктор копирования
    if (rows_ == 0 || cols_ == 0) { // Проверяем, пустая ли копируемая матрица
        data_ = nullptr; // Если пустая, данные не выделяем
        return; // Завершаем конструктор
    }
    data_ = new mpq_t[rows_ * cols_];  // Выделяем память под копию
    initElements(); // Инициализируем элементы
    for (size_t i = 0; i < rows_ * cols_; i++) mpq_set(data_[i], other.data_[i]); // Копируем значения
}

Matrix::Matrix(Matrix&& other) noexcept : rows_(other.rows_), cols_(other.cols_), data_(other.data_) { // Конструктор перемещения
    other.rows_ = 0; // Обнуляем количество строк источника
    other.cols_ = 0; // Обнуляем количество столбцов источника
    other.data_ = nullptr; // Обнуляем указатель источника
}

Matrix& Matrix::operator=(const Matrix& other) { // Оператор копирующего присваивания
    if (this != &other) { // Проверяем на самоприсваивание
        clearElements(); // Очищаем старые элементы
        delete[] data_; // Освобождаем старую память
        rows_ = other.rows_; // Копируем количество строк
        cols_ = other.cols_; // Копируем количество столбцов
        if (rows_ > 0 && cols_ > 0) { // Если размеры корректны
            data_ = new mpq_t[rows_ * cols_]; // Выделяем новую память
            initElements(); // Инициализируем элементы
            for (size_t i = 0; i < rows_ * cols_; i++) mpq_set(data_[i], other.data_[i]); // Копируем данные
        } else { // Если матрица пустая
            data_ = nullptr; // Указатель делаем пустым
        }
    }
    return *this; // Возвращаем ссылку на текущий объект
}

Matrix& Matrix::operator=(Matrix&& other) noexcept { // Оператор перемещающего присваивания
    if (this != &other) { // Проверяем на самоприсваивание
        clearElements(); // Очищаем старые элементы
        delete[] data_; // Освобождаем старую память
        rows_ = other.rows_; // Забираем количество строк
        cols_ = other.cols_; // Забираем количество столбцов
        data_ = other.data_; // Забираем указатель на данные
        other.rows_ = 0; // Обнуляем строки источника
        other.cols_ = 0; // Обнуляем столбцы источника
        other.data_ = nullptr; // Обнуляем указатель источника
    }
    return *this; // Возвращаем ссылку на текущий объект
}

Matrix::~Matrix() { // Деструктор матрицы
    clearElements(); // Очищаем память элементов GMP
    delete[] data_; // Освобождаем динамический массив
}

size_t Matrix::rows() const { return rows_; } // Возвращает количество строк
size_t Matrix::cols() const { return cols_; } // Возвращает количество столбцов
bool Matrix::empty() const { return rows_ == 0 || cols_ == 0; } // Проверяет, пустая ли матрица
Matrix::Row Matrix::operator[](size_t i) { return Row(data_ + i * cols_); } // Доступ к строке по индексу
Matrix::ConstRow Matrix::operator[](size_t i) const { return ConstRow(data_ + i * cols_); } // Константный доступ к строке

void Matrix::swapRows(size_t i, size_t j) { // Метод обмена двух строк матрицы
    if (i == j) return; // Если строки совпадают, ничего не делаем
    for (size_t col = 0; col < cols_; col++) { // Проходим по всем столбцам
        mpq_swap((*this)[i][col], (*this)[j][col]); // Меняем местами элементы двух строк
    }
}

// ------------------------------------------------------------
// Вспомогательные функции математики
// ------------------------------------------------------------

static size_t rowCount(const Matrix& A) { return A.rows(); } // Возвращает количество строк матрицы
static size_t colCount(const Matrix& A) { return A.cols(); } // Возвращает количество столбцов матрицы

static void checkMatrix(const Matrix& A, const string& name) { // Проверка матрицы на пустоту
    if (A.empty()) throw runtime_error("Ошибка: " + name + " пустая."); // Если пустая, выбрасываем исключение
}

static void checkSquareMatrix(const Matrix& A, const string& name) { // Проверка матрицы на квадратность
    checkMatrix(A, name); // Сначала проверяем на пустоту
    if (A.rows() != A.cols()) throw runtime_error("Ошибка: " + name + " должна быть квадратной."); // Если не квадратная, ошибка
}

static Matrix zeroMatrix(size_t rows, size_t cols) { // Создание нулевой матрицы
    mpq_t zero; mpq_init(zero); // Инициализируем дробь 0
    mpq_set_si(zero, 0, 1); // Устанавливаем значение 0/1
    Matrix C(rows, cols, zero); // Создаём матрицу, заполненную нулями
    mpq_clear(zero); // Очищаем временную переменную
    return C; // Возвращаем нулевую матрицу
}

static Matrix identityMatrix(size_t n) { // Создание единичной матрицы
    Matrix I = zeroMatrix(n, n); // Создаём нулевую матрицу n x n
    mpq_t one; mpq_init(one); mpq_set_si(one, 1, 1); // Инициализируем дробь 1
    for (size_t i = 0; i < n; i++) mpq_set(I[i][i], one); // Ставим 1 на главную диагональ
    mpq_clear(one); // Очищаем временную переменную
    return I; // Возвращаем единичную матрицу
}

static Matrix addMatrix(const Matrix& A, const Matrix& B) { // Сложение матриц
    if (A.rows() != B.rows() || A.cols() != B.cols()) throw runtime_error("Размеры не совпадают для сложения."); // Проверка размеров
    Matrix C = zeroMatrix(A.rows(), A.cols()); // Создаём нулевую матрицу результата
    for (size_t i = 0; i < A.rows(); i++) // Проходим по строкам
        for (size_t j = 0; j < A.cols(); j++) // Проходим по столбцам
            mpq_add(C[i][j], A[i][j], B[i][j]); // Складываем соответствующие элементы
    return C; // Возвращаем результат
}

static Matrix subtractMatrix(const Matrix& A, const Matrix& B) { // Вычитание матриц
    if (A.rows() != B.rows() || A.cols() != B.cols()) throw runtime_error("Размеры не совпадают для вычитания."); // Проверка размеров
    Matrix C = zeroMatrix(A.rows(), A.cols()); // Создаём нулевую матрицу результата
    for (size_t i = 0; i < A.rows(); i++) // Проходим по строкам
        for (size_t j = 0; j < A.cols(); j++) // Проходим по столбцам
            mpq_sub(C[i][j], A[i][j], B[i][j]); // Вычитаем соответствующие элементы
    return C; // Возвращаем результат
}

// ------------------------------------------------------------
// Публичные функции библиотеки
// ------------------------------------------------------------

void printMatrix(const Matrix& A, const string& title) { // Печать матрицы
    cout << title << ":" << endl; // Выводим заголовок
    for (size_t i = 0; i < A.rows(); i++) { // Проходим по строкам
        for (size_t j = 0; j < A.cols(); j++) cout << mpq_to_string(A[i][j]) << "\t"; // Выводим элементы с табуляцией
        cout << endl; // Переход на новую строку после каждой строки матрицы
    }
    cout << endl; // Пустая строка после матрицы
}

void printVector(const Vector& v, const string& title) { // Печать вектора
    cout << title << ":" << endl; // Выводим заголовок
    for (size_t i = 0; i < v.size(); i++) cout << mpq_to_string(v[i]) << endl; // Выводим элементы по одному на строку
    cout << endl; // Пустая строка после вектора
}

Vector multiplyMatrixVector(const Matrix& A, const Vector& x) { // Умножение матрицы на вектор
    if (A.cols() != x.size()) throw runtime_error("Несовместимые размеры для умножения."); // Проверка совместимости
    mpq_t zero; mpq_init(zero); // Инициализируем ноль
    Vector res(A.rows(), zero); // Создаём вектор результата, заполненный нулями
    mpq_clear(zero); // Очищаем временную переменную
    for (size_t i = 0; i < A.rows(); i++) // Проходим по строкам матрицы
        for (size_t j = 0; j < A.cols(); j++) // Проходим по столбцам
            my_mpq_addmul(res[i], A[i][j], x[j]); // Прибавляем A[i][j] * x[j] к результату
    return res; // Возвращаем результат
}

Matrix multiplyClassic(const Matrix& A, const Matrix& B) { // Классическое умножение матриц
    if (A.cols() != B.rows()) throw runtime_error("Матрицы несовместимы."); // Проверка совместимости
    Matrix C = zeroMatrix(A.rows(), B.cols()); // Создаём нулевую матрицу результата 
    for (size_t i = 0; i < A.rows(); i++) // Проходим по строкам A
        for (size_t k = 0; k < A.cols(); k++) // Проходим по общей размерности
            for (size_t j = 0; j < B.cols(); j++) // Проходим по столбцам B
                my_mpq_addmul(C[i][j], A[i][k], B[k][j]); // Накапливаем сумму произведений
    return C; // Возвращаем произведение
}

Matrix multiplyBlock(const Matrix& A, const Matrix& B, size_t blockSize) { // Блочное умножение матриц
    if (A.cols() != B.rows()) throw runtime_error("Матрицы несовместимы."); // Проверка совместимости
    Matrix C = zeroMatrix(A.rows(), B.cols()); // Создаём нулевую матрицу результата
    for (size_t i0 = 0; i0 < A.rows(); i0 += blockSize) // Перебираем блоки по строкам
        for (size_t j0 = 0; j0 < B.cols(); j0 += blockSize) // Перебираем блоки по столбцам
            for (size_t k0 = 0; k0 < A.cols(); k0 += blockSize) // Перебираем блоки по общей размерности
                for (size_t i = i0; i < min(i0 + blockSize, A.rows()); i++) // Проходим по строкам текущего блока
                    for (size_t k = k0; k < min(k0 + blockSize, A.cols()); k++) // Проходим по k-блоку
                        for (size_t j = j0; j < min(j0 + blockSize, B.cols()); j++) // Проходим по столбцам текущего блока
                            my_mpq_addmul(C[i][j], A[i][k], B[k][j]); // Накапливаем сумму произведений
    return C; // Возвращаем результат
}

// ------------------------------------------------------------
// Реализация алгоритма Штрассена
// ------------------------------------------------------------

static size_t nextPowerOfTwo(size_t n) { // Нахождение ближайшей степени двойки
    size_t res = 1; // Начинаем с 1
    while (res < n) res *= 2; // Умножаем на 2, пока не достигнем или не превысим n
    return res; // Возвращаем степень двойки
}

static Matrix padMatrix(const Matrix& A, size_t size) { // Дополнение матрицы нулями до размера size x size
    Matrix res = zeroMatrix(size, size); // Создаём нулевую квадратную матрицу
    for (size_t i = 0; i < A.rows(); i++) // Проходим по строкам исходной матрицы
        for (size_t j = 0; j < A.cols(); j++) // Проходим по столбцам
            mpq_set(res[i][j], A[i][j]); // Копируем элементы в новую матрицу
    return res; // Возвращаем дополненную матрицу
}

static Matrix cropMatrix(const Matrix& A, size_t rows, size_t cols) { // Обрезание матрицы до нужного размера
    Matrix res = zeroMatrix(rows, cols); // Создаём нулевую матрицу нужного размера
    for (size_t i = 0; i < rows; i++) // Проходим по строкам
        for (size_t j = 0; j < cols; j++) // Проходим по столбцам
            mpq_set(res[i][j], A[i][j]); // Копируем элементы из исходной матрицы
    return res; // Возвращаем обрезанную матрицу
}

static Matrix getSubMatrix(const Matrix& A, size_t rowStart, size_t colStart, size_t size) { // Взятие подматрицы
    Matrix res = zeroMatrix(size, size); // Создаём нулевую матрицу для подматрицы
    for (size_t i = 0; i < size; i++) // Проходим по строкам подматрицы
        for (size_t j = 0; j < size; j++) // Проходим по столбцам подматрицы
            mpq_set(res[i][j], A[rowStart + i][colStart + j]); // Копируем элемент с учётом смещения
    return res; // Возвращаем подматрицу
}

static Matrix joinMatrices(const Matrix& C11, const Matrix& C12, const Matrix& C21, const Matrix& C22) { // Сборка 4 блоков
    size_t half = C11.rows(); // Получаем размер половины матрицы
    Matrix res = zeroMatrix(half * 2, half * 2); // Создаём итоговую матрицу полного размера
    for (size_t i = 0; i < half; i++) { // Проходим по строкам блока
        for (size_t j = 0; j < half; j++) { // Проходим по столбцам блока
            mpq_set(res[i][j], C11[i][j]); // Копируем блок C11 в левый верхний угол 
            mpq_set(res[i][j + half], C12[i][j]); // Копируем блок C12 в правый верхний угол
            mpq_set(res[i + half][j], C21[i][j]); // Копируем блок C21 в левый нижний угол
            mpq_set(res[i + half][j + half], C22[i][j]); // Копируем блок C22 в правый нижний угол
        }
    }
    return res; // Возвращаем собранную матрицу
}

static Matrix strassenRecursive(const Matrix& A, const Matrix& B) { // Рекурсивная часть Штрассена
    size_t n = A.rows(); // Получаем размер квадратной матрицы
    if (n <= 32) return multiplyClassic(A, B);  // Для маленьких матриц используем классический метод

    size_t half = n / 2; // Делим размер пополам
    Matrix A11 = getSubMatrix(A, 0, 0, half), A12 = getSubMatrix(A, 0, half, half),
            A21 = getSubMatrix(A, half, 0, half), A22 = getSubMatrix(A, half, half, half); // Делим A на 4 блока
    Matrix B11 = getSubMatrix(B, 0, 0, half), B12 = getSubMatrix(B, 0, half, half),
            B21 = getSubMatrix(B, half, 0, half), B22 = getSubMatrix(B, half, half, half); // Делим B на 4 блока

    Matrix P1 = strassenRecursive(addMatrix(A11, A22), addMatrix(B11, B22)); // Вычисляем P1
    Matrix P2 = strassenRecursive(addMatrix(A21, A22), B11); // Вычисляем P2
    Matrix P3 = strassenRecursive(A11, subtractMatrix(B12, B22)); // Вычисляем P3
    Matrix P4 = strassenRecursive(A22, subtractMatrix(B21, B11)); // Вычисляем P4
    Matrix P5 = strassenRecursive(addMatrix(A11, A12), B22); // Вычисляем P5
    Matrix P6 = strassenRecursive(subtractMatrix(A21, A11), addMatrix(B11, B12)); // Вычисляем P6
    Matrix P7 = strassenRecursive(subtractMatrix(A12, A22), addMatrix(B21, B22)); // Вычисляем P7

    Matrix C11 = addMatrix(subtractMatrix(addMatrix(P1, P4), P5), P7); // Собираем блок C11
    Matrix C12 = addMatrix(P3, P5); // Собираем блок C12
    Matrix C21 = addMatrix(P2, P4); // Собираем блок C21
    Matrix C22 = addMatrix(subtractMatrix(addMatrix(P1, P3), P2), P6); // Собираем блок C22

    return joinMatrices(C11, C12, C21, C22); // Объединяем блоки и возвращаем результат
}

Matrix multiplyStrassen(const Matrix& A, const Matrix& B) { // Умножение матриц алгоритмом Штрассена
    checkMatrix(A, "A"); // Проверяем матрицу A на пустоту
    checkMatrix(B, "B"); // Проверяем матрицу B на пустоту
    if (A.cols() != B.rows()) throw runtime_error("Несовместимые размеры матриц."); // Проверка совместимости
    size_t size = nextPowerOfTwo(max({A.rows(), A.cols(), B.cols()})); // Находим степень двойки для дополнения
    Matrix res = strassenRecursive(padMatrix(A, size), padMatrix(B, size)); // Умножаем дополненные матрицы
    return cropMatrix(res, A.rows(), B.cols()); // Обрезаем результат до исходных размеров
}

// ------------------------------------------------------------
// Методы решения систем и нахождения обратной матрицы
// ------------------------------------------------------------

Vector solveGauss(Matrix A, Vector b) { // Решение СЛАУ методом Гаусса
    checkSquareMatrix(A, "A"); // Проверяем, что матрица квадратная
    size_t n = A.rows(); // Сохраняем размер системы
    if (b.size() != n) throw runtime_error("Размер вектора b не совпадает с матрицей."); // Проверка размера b

    for (size_t k = 0; k < n; k++) { // Прямой ход: проходим по всем столбцам
        size_t pivot = k; // Инициализируем индекс ведущей строки
        while (pivot < n && mpq_is_zero(A[pivot][k])) pivot++; // Ищем ненулевой элемент в столбце
        if (pivot == n) throw runtime_error("Система не имеет единственного решения."); // Если не нашли, матрица вырождена
        A.swapRows(k, pivot); // Меняем строки местами
        mpq_swap(b[k], b[pivot]); // Меняем элементы вектора b

        for (size_t i = k + 1; i < n; i++) { // Обнуляем элементы ниже диагонали
            mpq_t factor; mpq_init(factor); // Инициализируем множитель
            mpq_div(factor, A[i][k], A[k][k]); // Вычисляем множитель = A[i][k] / A[k][k]
            for (size_t j = k; j < n; j++) my_mpq_submul(A[i][j], factor, A[k][j]); // Вычитаем строку k, умноженную на factor
            my_mpq_submul(b[i], factor, b[k]); // Применяем то же преобразование к b
            mpq_clear(factor); // Очищаем множитель
        }
    }

    mpq_t zero; mpq_init(zero); // Инициализируем ноль для вектора решений
    Vector res(n, zero); // Создаём вектор решений, заполненный нулями
    mpq_clear(zero); // Очищаем временную переменную

    for (int i = (int)n - 1; i >= 0; i--) { // Обратный ход: идём снизу вверх
        mpq_t sum; mpq_init(sum); // Инициализируем сумму
        for (size_t j = (size_t)i + 1; j < n; j++) my_mpq_addmul(sum, A[i][j], res[j]); // Накапливаем сумму известных членов
        mpq_sub(res[i], b[i], sum); // Вычитаем сумму из правой части
        mpq_div(res[i], res[i], A[i][i]); // Делим на диагональный элемент
        mpq_clear(sum); // Очищаем сумму
    }
    return res; // Возвращаем вектор решений
}

Vector solveJordanGauss(Matrix A, Vector b) { // Решение СЛАУ методом Жордана-Гаусса
    checkSquareMatrix(A, "A"); // Проверяем, что матрица квадратная
    size_t n = A.rows(); // Сохраняем размер системы
    for (size_t k = 0; k < n; k++) { // Проходим по каждому столбцу
        size_t pivot = k; // Инициализируем индекс ведущей строки
        while (pivot < n && mpq_is_zero(A[pivot][k])) pivot++; // Ищем ненулевой элемент
        if (pivot == n) throw runtime_error("Система вырожденная."); // Если не нашли, ошибка
        A.swapRows(k, pivot); // Меняем строки
        mpq_swap(b[k], b[pivot]); // Меняем элементы b

        mpq_t pVal; mpq_init(pVal); // Инициализируем ведущий элемент
        mpq_set(pVal, A[k][k]); // Сохраняем его значение
        for (size_t j = 0; j < n; j++) mpq_div(A[k][j], A[k][j], pVal); // Нормируем строку A
        mpq_div(b[k], b[k], pVal); // Нормируем элемент b
        mpq_clear(pVal); // Очищаем временную переменную

        for (size_t i = 0; i < n; i++) { // Обнуляем все остальные элементы столбца
            if (i == k) continue; // Пропускаем саму ведущую строку
            mpq_t factor; mpq_init(factor); // Инициализируем множитель
            mpq_set(factor, A[i][k]); // Берём коэффициент, который нужно обнулить
            for (size_t j = 0; j < n; j++) my_mpq_submul(A[i][j], factor, A[k][j]); // Вычитаем нормированную строку
            my_mpq_submul(b[i], factor, b[k]); // Применяем преобразование к b
            mpq_clear(factor); // Очищаем множитель
        }
    }
    return b; // После преобразований b содержит решение
}

Matrix inverseGauss(const Matrix& A) { // Нахождение обратной матрицы методом Гаусса
    checkSquareMatrix(A, "A"); // Проверяем квадратность
    size_t n = A.rows(); // Сохраняем размер
    Matrix res = zeroMatrix(n, n); // Создаём нулевую матрицу для результата
    mpq_t one, zero; // Объявляем 1 и 0
    mpq_init(one); mpq_set_si(one, 1, 1); // Инициализируем 1
    mpq_init(zero); mpq_set_si(zero, 0, 1); // Инициализируем 0
    for (size_t col = 0; col < n; col++) { // Проходим по каждому столбцу обратной матрицы
        Vector e(n, zero); // Создаём нулевой вектор
        mpq_set(e[col], one); // Ставим 1 в позицию col
        Vector sol = solveGauss(A, e); // Решаем систему A*x = e
        for (size_t row = 0; row < n; row++) mpq_set(res[row][col], sol[row]); // Записываем решение в столбец res
    }
    mpq_clear(one); mpq_clear(zero); // Очищаем временные переменные
    return res; // Возвращаем обратную матрицу
}

Matrix inverseJordanGauss(Matrix A) { // Нахождение обратной матрицы методом Жордана-Гаусса
    checkSquareMatrix(A, "A"); // Проверяем квадратность
    size_t n = A.rows(); // Сохраняем размер
    Matrix I = identityMatrix(n); // Создаём единичную матрицу
    for (size_t k = 0; k < n; k++) { // Проходим по каждому столбцу
        size_t pivot = k; // Инициализируем индекс ведущей строки
        while (pivot < n && mpq_is_zero(A[pivot][k])) pivot++; // Ищем ненулевой элемент
        if (pivot == n) throw runtime_error("Обратной матрицы не существует."); // Если не нашли, матрица вырождена
        A.swapRows(k, pivot); // Меняем строки в A
        I.swapRows(k, pivot); // Меняем соответствующие строки в I

        mpq_t pVal; mpq_init(pVal); // Инициализируем ведущий элемент
        mpq_set(pVal, A[k][k]); // Сохраняем его
        for (size_t j = 0; j < n; j++) { // Нормируем строку k
            mpq_div(A[k][j], A[k][j], pVal); // Делим строку A на pVal
            mpq_div(I[k][j], I[k][j], pVal); // Делим строку I на pVal
        }
        mpq_clear(pVal); // Очищаем временную переменную

        for (size_t i = 0; i < n; i++) { // Обнуляем остальные элементы столбца
            if (i == k) continue; // Пропускаем ведущую строку
            mpq_t factor; mpq_init(factor); // Инициализируем множитель
            mpq_set(factor, A[i][k]); // Берём коэффициент
            for (size_t j = 0; j < n; j++) { // Применяем преобразование ко всем столбцам
                my_mpq_submul(A[i][j], factor, A[k][j]); // Обновляем A
                my_mpq_submul(I[i][j], factor, I[k][j]); // Обновляем I
            }
            mpq_clear(factor); // Очищаем множитель
        }
    }
    return I; // После преобразований I содержит обратную матрицу
}