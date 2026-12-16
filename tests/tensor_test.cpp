#include "OsterLib/linalgebra/Strategy.h"
#include "OsterLib/linalgebra/LinearObject.h"
#include <gtest/gtest.h>


TEST(LinAlgebra,ContractionTest_Tensor_3_Rank_1){
    linalgebra::LinearObject<false,long double,2,2,2> lo;
    static_assert(linalgebra::LinearObject<false,long double,2,2,2>::bounds_ok<2,1,1>());
    static_assert(linalgebra::LinearSubObject<linalgebra::LinearObject<false,long double,2,2,2>>::bounds_ok<2,1,1>());
    //linalgebra::LinearSubObject<linalgebra::LinearObject<false,long double,2,2,2>> lso;
    //lso.data();
    lo.element<1,1,1>() = 1;
    lo.element<2,1,1>() = 2;
    lo.element<1,2,1>() = 3;
    lo.element<2,2,1>() = 4;
    lo.element<1,1,2>() = 5;
    lo.element<2,1,2>() = 6;
    lo.element<1,2,2>() = 7;
    lo.element<2,2,2>() = 8;
    linalgebra::print(linalgebra::Contraction<1,2>()(lo));
    //[16, 20]
}

TEST(LinAlgebra,ContractionTest_Tensor_3_Rank_2){
    linalgebra::LinearObject<false, long double, 2, 2, 2> t;
    t.element<1,1,1>() = 0; t.element<1,1,2>() = 1;
    t.element<1,2,1>() = 2; t.element<1,2,2>() = 3;
    t.element<2,1,1>() = 4; t.element<2,1,2>() = 5;
    t.element<2,2,1>() = 6; t.element<2,2,2>() = 7;

    linalgebra::print(linalgebra::Contraction<0>()(t));

    //[[4, 6], [8, 10]]
}

TEST(LinAlgebra,ContractionTest_Tensor_3_Rank_3){
    linalgebra::LinearObject<false, long double,2, 3, 2> t;
    // flat: i*6 + j*2 + k
    for (std::size_t i = 0; i < 12; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(linalgebra::Contraction<0,2>()(t));
    //[14, 22, 30]
}

TEST(LinAlgebra,ContractionTest_Tensor_3_Rank_4){
    linalgebra::LinearObject<false, long double, 3, 2, 2> t;
    // flat: i*4 + j*2 + k
    for (std::size_t i = 0; i < 12; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(linalgebra::Contraction<1>()(t));
    //[[2, 4], [10, 12], [18, 20]]
}

TEST(LinAlgebra,ContractionTest_Tensor_3_Rank_5){
    linalgebra::LinearObject<false, long double,2, 2, 2, 2> t;
    // flat: i*8 + j*4 + k*2 + l
    for (std::size_t i = 0; i < 16; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(linalgebra::Contraction<1,3>()(t));
    //[[10, 18], [42, 50]]
}

TEST(LinAlgebra,ContractionTest_Tensor_4_Rank_1){
    linalgebra::LinearObject<false, long double, 2, 2, 2, 2> t;
    for (std::size_t i = 0; i < 16; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(linalgebra::Contraction<0,1,2,3>()(t));
    //120
}

TEST(LinAlgebra,ContractionTest_Tensor_5_Rank_1){
    linalgebra::LinearObject<false, long double,2, 2, 2, 2, 2> t;
    // flat: i*16 + j*8 + k*4 + l*2 + m
    for (std::size_t i = 0; i < 32; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(linalgebra::Contraction<0,2,4>()(t));
    //[[84, 100], [148, 164]]
}

TEST(LinAlgebra,InnerProductTest_Tensor_5_Rank_1){
    linalgebra::LinearObject<false, long double,2, 2, 2, 2, 2> t1;
    // flat: i*16 + j*8 + k*4 + l*2 + m
    for (std::size_t i = 0; i < 32; ++i) t1.array()[i] = static_cast<long double>(i);

    linalgebra::LinearObject<false, long double,2, 2, 2, 2, 2> t2;
    // flat: i*16 + j*8 + k*4 + l*2 + m
    for (std::size_t i = 0; i < 32; ++i) t2.array()[i] = static_cast<long double>(i);

    std::cout<<linalgebra::InnerProduct()(t1,t2)<<std::endl;
    //[[84, 100], [148, 164]]
}

TEST(LinAlgebra,TransposeTest_Tensor_5_Rank_1){
    linalgebra::LinearObject<false, long double,2, 2, 2, 2, 2> t;
    // flat: i*16 + j*8 + k*4 + l*2 + m
    for (std::size_t i = 0; i < 32; ++i) t.array()[i] = static_cast<long double>(i);

    linalgebra::print(t);
    linalgebra::print(linalgebra::Transpose()(t));
    //[[84, 100], [148, 164]]
}

namespace {
    // Заполняет матрицу из 2D-массива: element<r,c> соответствует vals[r-1][c-1]
    // (первый ранг — самый значимый, значит раскладка row-major).
    template<std::size_t N>
    linalgebra::LinearObject<false, long double, N, N>
    make_matrix(const long double (&vals)[N][N]){
        linalgebra::LinearObject<false, long double, N, N> m;
        for(std::size_t r = 0; r < N; ++r)
            for(std::size_t c = 0; c < N; ++c)
                m.array()[r * N + c] = vals[r][c];
        return m;
    }
}

TEST(LinAlgebra, Determinant_2x2){
    auto m = make_matrix<2>({{1, 2},
                             {3, 4}});
    // 1*4 - 2*3 = -2
    EXPECT_NEAR(linalgebra::Determinant()(m), -2.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_2x2_Identity){
    auto m = make_matrix<2>({{1, 0},
                             {0, 1}});
    EXPECT_NEAR(linalgebra::Determinant()(m), 1.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_3x3){
    auto m = make_matrix<3>({{1, 2, 3},
                             {0, 1, 4},
                             {5, 6, 0}});
    // 1*(1*0-4*6) - 2*(0*0-4*5) + 3*(0*6-1*5) = -24 + 40 - 15 = 1
    EXPECT_NEAR(linalgebra::Determinant()(m), 1.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_3x3_Singular){
    auto m = make_matrix<3>({{1, 2, 3},
                             {4, 5, 6},
                             {7, 8, 9}});
    // строки линейно зависимы (r3 = 2*r2 - r1) -> 0
    EXPECT_NEAR(linalgebra::Determinant()(m), 0.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_4x4){
    auto m = make_matrix<4>({{1, 0, 2, -1},
                             {3, 0, 0,  5},
                             {2, 1, 4, -3},
                             {1, 0, 5,  0}});
    // Разложение по второму столбцу: единственный ненулевой элемент (3,2),
    // cofactor = (-1)^5 * det[[1,2,-1],[3,0,5],[1,5,0]] = -1 * (-30) = 30
    EXPECT_NEAR(linalgebra::Determinant()(m), 30.0L, 1e-9L);
}

TEST(LinAlgebra, Determinant_4x4_Identity){
    auto m = make_matrix<4>({{1, 0, 0, 0},
                             {0, 1, 0, 0},
                             {0, 0, 1, 0},
                             {0, 0, 0, 1}});
    EXPECT_NEAR(linalgebra::Determinant()(m), 1.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_5x5_Triangular){
    auto m = make_matrix<5>({{2, 0, 0, 0, 0},
                             {1, 3, 0, 0, 0},
                             {0, 1, 4, 0, 0},
                             {1, 0, 1, 5, 0},
                             {2, 1, 0, 1, 6}});
    // Нижнетреугольная: det = 2*3*4*5*6 = 720
    EXPECT_NEAR(linalgebra::Determinant()(m), 720.0L, 1e-7L);
}

TEST(LinAlgebra, Determinant_5x5_PermutationLike){
    // 5x5 с антидиагональю: det = sign * prod.
    // Перестановка, переводящая (1..5) в (5..1), имеет знак (-1)^(5*4/2) = +1,
    // элементы антидиагонали 1,2,3,4,5 -> det = 120.
    auto m = make_matrix<5>({{0, 0, 0, 0, 1},
                             {0, 0, 0, 2, 0},
                             {0, 0, 3, 0, 0},
                             {0, 4, 0, 0, 0},
                             {5, 0, 0, 0, 0}});
    EXPECT_NEAR(linalgebra::Determinant()(m), 120.0L, 1e-7L);
}

TEST(LinAlgebra, Determinant_On_SubObject){
    auto m = make_matrix<4>({{1, 0, 2, -1},
                             {3, 0, 0,  5},
                             {2, 1, 4, -3},
                             {1, 0, 5,  0}});
    // Исключаем строку 4 и столбец 4 (индексация с 1):
    // остаётся [[1,0,2],[3,0,0],[2,1,4]] -> det = 6
    auto so = m.subobject<4, 4>();
    static_assert(std::decay_t<decltype(so)>::ranks()[0] == 3);
    static_assert(std::decay_t<decltype(so)>::ranks()[1] == 3);
    EXPECT_NEAR(linalgebra::Determinant()(so), 6.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_On_View){
    auto m = make_matrix<3>({{1, 2, 3},
                             {0, 1, 4},
                             {5, 6, 0}});
    auto v = m.take_view();
    EXPECT_NEAR(linalgebra::Determinant()(v), 1.0L, 1e-12L);
}

TEST(LinAlgebra, Determinant_Linearity_Column_Swap){
    // Перестановка двух столбцов меняет знак детерминанта.
    auto m  = make_matrix<3>({{1, 2, 3},
                              {0, 1, 4},
                              {5, 6, 0}});
    auto sw = make_matrix<3>({{3, 2, 1},
                              {4, 1, 0},
                              {0, 6, 5}});
    auto d1 = linalgebra::Determinant()(m);
    auto d2 = linalgebra::Determinant()(sw);
    EXPECT_NEAR(d1, -d2, 1e-12L);
}

TEST(LinAlgebra,SubObjectTest_Init){
    linalgebra::LinearObject<false, long double,4, 4> t;
    t.element<1,1>() = 1;
    t.element<1,2>() = 2;
    t.element<1,3>() = 3;
    t.element<1,4>() = 4;
    t.element<2,1>() = 5;
    t.element<2,2>() = 6;
    t.element<2,3>() = 7;
    t.element<2,4>() = 8;
    t.element<3,1>() = 9;
    t.element<3,2>() = 10;
    t.element<3,3>() = 11;
    t.element<3,4>() = 12;
    t.element<4,1>() = 13;
    t.element<4,2>() = 14;
    t.element<4,3>() = 15;
    t.element<4,4>() = 16;

    auto so = t.subobject<2,2>();
    // flat: i*16 + j*8 + k*4 + l*2 + m
    so.element<1>();
    linalgebra::print(t);
    linalgebra::print(so);
    //[[84, 100], [148, 164]]
}

TEST(LinAlgebra,GaussTest){
    using namespace linalgebra;
    LinearObject<false,long double,4,4> lo;
    lo[1][1]=1;
    lo[1][2]=2;
    lo[1][3]=3;
    lo[1][4]=4;
    lo[2][1]=5;
    lo[2][2]=0;
    lo[2][3]=0;
    lo[2][4]=4;
    lo[3][1]=9;
    lo[3][2]=0;
    lo[3][3]=11;
    lo[3][4]=12;
    lo[4][1]=13;
    lo[4][2]=14;
    lo[4][3]=15;
    lo[4][4]=16;

    print(GaussUpperTriangle()(lo));
}

#include <random>

TEST(LinAlgebra,SubObject_Print){
    using namespace linalgebra;
    {
    LinearObject<false,long double,3,3,3> lo;
    lo[1][1][1]=1;
    lo[1][1][2]=2;
    lo[1][1][3]=3;
    lo[1][2][1]=4;
    lo[1][2][2]=5;
    lo[1][2][3]=6;
    lo[1][3][1]=7;
    lo[1][3][2]=8;
    lo[1][3][3]=9;
    lo[2][1][1]=10;
    lo[2][1][2]=11;
    lo[2][1][3]=12;
    lo[2][2][1]=13;
    lo[2][2][2]=14;
    lo[2][2][3]=15;
    lo[2][3][1]=16;
    lo[2][3][2]=17;
    lo[2][3][3]=18;
    lo[3][1][1]=19;
    lo[3][1][2]=20;
    lo[3][1][3]=21;
    lo[3][2][1]=22;
    lo[3][2][2]=23;
    lo[3][2][3]=24;
    lo[3][3][1]=25;
    lo[3][3][2]=26;
    lo[3][3][3]=27;
    auto lso = lo.subobject<2,2,2>();
    LinearObject<false,long double,2,2,2> other_lo;
    other_lo[1][1][1]=1;
    other_lo[1][1][2]=3;
    other_lo[1][2][1]=7;
    other_lo[1][2][2]=9;
    other_lo[2][1][1]=19;
    other_lo[2][1][2]=21;
    other_lo[2][2][1]=25;
    other_lo[2][2][2]=27;

    EXPECT_EQ(other_lo,lso);
    std::ostringstream os;
    print(lso,os);
    EXPECT_EQ(os.str(),"[[[1, 3],\n [7, 9]],\n [[19, 21],\n [25, 27]]]\n");
    }
    {
        LinearObject<false,long double,10,10> lo;
        std::mt19937 gen(42);                                 // фиксированный сид
        std::uniform_int_distribution<long long> dist(-99, 99);

        for(std::size_t i=1;i<=10;++i)
            for(std::size_t j=1;j<=10;++j)
                lo[i][j] = dist(gen);
        auto lso = lo.subobject<2,2>();
        print(lso);
        auto s11 = lso.subobject<1,1>();
        print(s11);
        print(lo);
        for(std::size_t i=1;i<=8;++i)
            for(std::size_t j=1;j<=8;++j)
                EXPECT_EQ(s11[i][j], lo[2+i][2+j]);   // s11[1][1] = lo[3][3], а не lo[3][2]
        LinearObject<false,long double,9,9> other_lo;
        for(std::size_t i=1;i<=9;++i)
            for(std::size_t j=1;j<=9;++j)
                other_lo[i][j] = lo[i>=2?i+1:i][j>=2?j+1:j];
        using other_lo_t = decltype(other_lo);
        using lso_t = decltype(lso);
        EXPECT_EQ((Determinant().template operator()<decltype(other_lo),Determinant::GAUSS>(other_lo)),
            (Determinant().template operator()<decltype(lso),Determinant::MINOR>(lso)));
        
    }
}

namespace linalgebra{
    using x = DropRanks<LinearObject<false,int,4,4,4,4>,1>::type;
    static_assert(isLinearSubObject<LinearSubObject<LinearObject<true,int,4,4,4,4>,1>>::value);
    static_assert(osterlib::Sum<std::integer_sequence<std::size_t,1,1,1>>::value==3);
    using y = DropRanks<LinearSubObject<LinearObject<true,int,4,4,4,4>,1>,2>::type;
}

int main(int argc,char* argv[]){
    testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}

static_assert(linalgebra::isLinearSubObject<linalgebra::LinearSubObject<linalgebra::LinearObject<true,int,4,4,4,4>,2,2,2>>::value);
static_assert(linalgebra::isLinearSubObject<linalgebra::LinearSubObject<linalgebra::LinearSubObject<linalgebra::LinearObject<true,int,4,4,4,4>,2,2,2>,1>>::value);
static_assert(linalgebra::isLinearObject<linalgebra::LinearObject<true,int,4,4,4,4>>::value);
static_assert(linalgebra::LinearSubObject<linalgebra::LinearObject<false, long double, 4, 4>, 2, 2>::ranks()[1]==3);