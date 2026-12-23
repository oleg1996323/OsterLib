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
    std::cout<<os.str()<<std::endl;
    std::cout<<"[[[   1,    3],\n [   7,    9]],\n [[  19,   21],\n [  25,   27]]]\n"<<std::endl;
    EXPECT_EQ(os.str(),"[[[   1,    3],\n [   7,    9]],\n [[  19,   21],\n [  25,   27]]]\n");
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
        EXPECT_NEAR((Determinant().template operator()<lso_t,Determinant::GAUSS>(lso)),
            (Determinant().template operator()<other_lo_t,Determinant::MINOR>(other_lo)),std::numeric_limits<long double>::epsilon());
        
    }
}

TEST(LinAlgebra, SubObject_ConstAccess){
    using namespace linalgebra;
    LinearObject<false, long double, 4, 4> lo;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    const auto& clo = lo;
    auto lso = clo.subobject<2, 2>();
    static_assert(std::decay_t<decltype(lso)>::ranks()[0] == 3);
    static_assert(std::decay_t<decltype(lso)>::ranks()[1] == 3);
    EXPECT_EQ(lso[1][1], 11.0L);
    EXPECT_EQ(lso[1][2], 13.0L);
    EXPECT_EQ(lso[1][3], 14.0L);
    EXPECT_EQ(lso[2][1], 31.0L);
    EXPECT_EQ(lso[2][2], 33.0L);
    EXPECT_EQ(lso[3][3], 44.0L);
    EXPECT_EQ((lso.template element<2, 2>()), 33.0L);
}

TEST(LinAlgebra, SubObject_FromView){
    using namespace linalgebra;
    LinearObject<false, long double, 4, 4> lo;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto v = lo.take_view();
    static_assert(decltype(v)::is_view);

    auto lso = v.subobject<2, 2>();
    EXPECT_EQ(lso[1][1], 11.0L);
    EXPECT_EQ(lso[2][2], 33.0L);

    //mutation by LSO have to mutate LO also
    lso[1][1] = 999.0L;
    EXPECT_EQ(lo[1][1], 999.0L);
}

TEST(LinAlgebra, SubObject_Nested_3Levels){
    using namespace linalgebra;
    LinearObject<false, long double, 6, 6> lo;
    for(std::size_t i = 1; i <= 6; ++i)
        for(std::size_t j = 1; j <= 6; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    //l1 excludes lo row 2, col 2.
    //Got lo rows/cols {1,3,4,5,6}
    //
    //l2 excludes l1 row 1 (=lo row 1), col 1.
    //Got lo {3,4,5,6}
    
    //l3 excludes l2 row 2 (=lo row 4), col 2.
    //Got lo {3,5,6}
    auto l1 = lo.subobject<2, 2>();
    auto l2 = l1.subobject<1, 1>();
    auto l3 = l2.subobject<2, 2>();

    static_assert(std::decay_t<decltype(l3)>::ranks()[0] == 3);
    static_assert(std::decay_t<decltype(l3)>::ranks()[1] == 3);
    EXPECT_EQ(l3[1][1], 33.0L);
    EXPECT_EQ(l3[1][2], 35.0L);
    EXPECT_EQ(l3[1][3], 36.0L);
    EXPECT_EQ(l3[2][1], 53.0L);
    EXPECT_EQ(l3[2][2], 55.0L);
    EXPECT_EQ(l3[3][3], 66.0L);
    EXPECT_EQ((l3.template element<3, 3>()), 66.0L);

    //2-step access by element<> have to be equal to direct access' result
    auto row2 = l3.element<2>();
    EXPECT_EQ(row2[1], 53.0L);
    EXPECT_EQ(row2[2], 55.0L);
    EXPECT_EQ(row2[3], 56.0L);
}

TEST(LinAlgebra, SubObject_DifferentExclusions){
    using namespace linalgebra;
    LinearObject<false, long double, 5, 5> lo;
    for(std::size_t i = 1; i <= 5; ++i)
        for(std::size_t j = 1; j <= 5; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<2, 4>();
    //Exclude lo row 2, col 4.
    //Got rows {1,3,4,5}, cols {1,2,3,5}
    EXPECT_EQ(lso[1][1], 11.0L);
    EXPECT_EQ(lso[1][2], 12.0L);
    EXPECT_EQ(lso[1][3], 13.0L);
    EXPECT_EQ(lso[1][4], 15.0L);
    EXPECT_EQ(lso[2][1], 31.0L);
    EXPECT_EQ(lso[4][4], 55.0L);
}

TEST(LinAlgebra, SubObject_PartialExclusion){
    using namespace linalgebra;
    LinearObject<false, long double, 4, 4> lo;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    //0-axis not excluded
    auto lso = lo.subobject<0, 2>();
    static_assert(std::decay_t<decltype(lso)>::ranks()[0] == 4);
    static_assert(std::decay_t<decltype(lso)>::ranks()[1] == 3);
    EXPECT_EQ(lso[1][1], 11.0L);
    EXPECT_EQ(lso[1][2], 13.0L);
    EXPECT_EQ(lso[1][3], 14.0L);
    EXPECT_EQ(lso[4][3], 44.0L);
}

TEST(LinAlgebra, SubObject_NoExclusions){
    using namespace linalgebra;
    LinearObject<false, long double, 3, 3> lo;
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<0, 0>();
    static_assert(std::decay_t<decltype(lso)>::ranks()[0] == 3);
    static_assert(std::decay_t<decltype(lso)>::ranks()[1] == 3);
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            EXPECT_EQ(lso[i][j], lo[i][j]);
}

TEST(LinAlgebra, SubObject_ToObject){
    using namespace linalgebra;
    LinearObject<false, long double, 4, 4> lo;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<2, 2>();
    auto obj = lso.to_object();
    static_assert(!decltype(obj)::is_view);
    static_assert(decltype(obj)::total() == 9);
    EXPECT_EQ(obj[1][1], 11.0L);
    EXPECT_EQ(obj[2][2], 33.0L);
    EXPECT_EQ(obj[3][3], 44.0L);

    //Changing by obj haven't to modify lo (by value)
    obj[1][1] = -1.0L;
    EXPECT_EQ(lo[1][1], 11.0L);
}

TEST(LinAlgebra, SubObject_ToObjectNested){
    using namespace linalgebra;
    LinearObject<false, long double, 5, 5> lo;
    for(std::size_t i = 1; i <= 5; ++i)
        for(std::size_t j = 1; j <= 5; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto l3 = lo.subobject<2,2>().subobject<1,1>().subobject<2,2>();
    auto obj = l3.to_object();
    static_assert(decltype(obj)::ranks()[0] == 2);
    //l1: lo rows {1,3,4,5}; l2: {3,4,5}; l3: {3,5}
    EXPECT_EQ(obj[1][1], 33.0L);
    EXPECT_EQ(obj[1][2], 35.0L);
    EXPECT_EQ(obj[2][1], 53.0L);
    EXPECT_EQ(obj[2][2], 55.0L);
}

TEST(LinAlgebra, SubObject_EqualityWithLO){
    using namespace linalgebra;
    LinearObject<false, long double, 4, 4> lo;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<2, 2>();

    LinearObject<false, long double, 3, 3> expected;
    expected[1][1] = 11; expected[1][2] = 13; expected[1][3] = 14;
    expected[2][1] = 31; expected[2][2] = 33; expected[2][3] = 34;
    expected[3][1] = 41; expected[3][2] = 43; expected[3][3] = 44;

    EXPECT_EQ(expected, lso);
    EXPECT_EQ(expected, lso.to_object());
    //different ranks
    EXPECT_NE(expected, lo);
}

TEST(LinAlgebra, SubObject_ModifyPropagates){
    using namespace linalgebra;
    LinearObject<false, long double, 3, 3> lo;
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<2, 2>();
    lso[1][1] = 999.0L;
    EXPECT_EQ(lo[1][1], 999.0L);
    lo[3][3] = 888.0L;
    EXPECT_EQ(lso[2][2], 888.0L);
}

TEST(LinAlgebra, SubObject_DeterminantNested){
    using namespace linalgebra;
    LinearObject<false, long double, 5, 5> lo;
    for(std::size_t i = 1; i <= 5; ++i)
        for(std::size_t j = 1; j <= 5; ++j)
            lo[i][j] = (i == j) ? 1.0L : 0.0L;
    lo[3][3] = 2.0L;

    EXPECT_NEAR(Determinant()(lo), 2.0L, 1e-12L);
    auto lso = lo.subobject<3, 3>();
    EXPECT_NEAR(Determinant()(lso), 1.0L, 1e-12L);
    auto lso2 = lso.subobject<2, 2>();
    EXPECT_NEAR(Determinant()(lso2), 1.0L, 1e-12L);
}

TEST(LinAlgebra, SubObject_OutputFormat){
    using namespace linalgebra;
    LinearObject<false, long double, 3, 3> lo;
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            lo[i][j] = static_cast<long double>(i*10 + j);

    auto lso = lo.subobject<2, 2>();
    std::ostringstream os;
    print(lso, os);
    EXPECT_NE(std::string::npos, os.str().find("11"));
    EXPECT_NE(std::string::npos, os.str().find("33"));
    EXPECT_EQ(std::string::npos, os.str().find("12"));  // 12 excluded
    EXPECT_EQ(std::string::npos, os.str().find("21"));  // 21 excluded
}

TEST(LinAlgebra, SubObject_BoundsError){
    using namespace linalgebra;
    LinearObject<false, long double, 3, 3> lo;
    auto lso = lo.subobject<2, 2>();    // ranks {2, 2}
    EXPECT_THROW(lso[0][1], osterlib::ContextedError);
    EXPECT_THROW(lso[3][1], osterlib::ContextedError);
    EXPECT_THROW(lso[1][0], osterlib::ContextedError);
    EXPECT_THROW(lso[1][3], osterlib::ContextedError);
}

TEST(LinAlgebra, SubObject_5DExclusions){
    using namespace linalgebra;
    LinearObject<false, long double, 2, 3, 2, 3, 2> lo;
    for(std::size_t i = 0; i < 72; ++i)
        lo.array()[i] = static_cast<long double>(i);

    //Excluding: axis 0 idx 1, axis 1 idx 2, axis 3 idx 3
    auto lso = lo.subobject<1, 2, 0, 3, 0>();
    static_assert(std::decay_t<decltype(lso)>::ranks()[0] == 1);
    static_assert(std::decay_t<decltype(lso)>::ranks()[1] == 2);
    static_assert(std::decay_t<decltype(lso)>::ranks()[2] == 2);
    static_assert(std::decay_t<decltype(lso)>::ranks()[3] == 2);
    static_assert(std::decay_t<decltype(lso)>::ranks()[4] == 2);
    static_assert(std::decay_t<decltype(lso)>::total() == 16);

    //lo[2][1][1][1][1] (1-based) = 1-based idx (2,1,1,1,1) → 0-based (1,0,0,0,0)
    //offset = 1*36 + 0*12 + 0*6 + 0*2 + 0 = 36
    EXPECT_EQ(lso[1][1][1][1][1], 36.0L);
    //lo[2][3][1][1][1] (axis 1 idx 2 исключён → visible idx 2 = lo idx 3)
    //0-based (1,2,0,0,0) = 1*36 + 2*12 = 60
    EXPECT_EQ(lso[1][2][1][1][1], 60.0L);
}

TEST(LinAlgebra, SubObject_StressTest){
    using namespace linalgebra;
    std::mt19937 gen(1234);
    std::uniform_int_distribution<long long> dist(-999, 999);

    LinearObject<false, long double, 8, 8> lo;
    for(std::size_t i = 1; i <= 8; ++i)
        for(std::size_t j = 1; j <= 8; ++j)
            lo[i][j] = static_cast<long double>(dist(gen));

    auto lso = lo.subobject<3, 5>();
    for(std::size_t i = 1; i <= 7; ++i){
        for(std::size_t j = 1; j <= 7; ++j){
            std::size_t li = (i < 3) ? i : i + 1;
            std::size_t lj = (j < 5) ? j : j + 1;
            EXPECT_EQ(lso[i][j], lo[li][lj]) << "i=" << i << " j=" << j;
        }
    }
    //before both excluded axis
    EXPECT_EQ((lso.template element<1, 1>()), lo[1][1]);
    //before both excluded axis
    EXPECT_EQ((lso.template element<2, 4>()), lo[2][4]);
    //after both excluded axis
    EXPECT_EQ((lso.template element<3, 5>()), lo[4][6]);
    //after excluded axis 0, before excluded axis 1
    EXPECT_EQ((lso.template element<3, 4>()), lo[4][4]);
    //before excluded axis 0, after excluded axis 1
    EXPECT_EQ((lso.template element<2, 5>()), lo[2][6]);
    // right-bottom corner
    EXPECT_EQ((lso.template element<7, 7>()), lo[8][8]);
}

TEST(LinAlgebra, SubObject_NestedStressTest){
    using namespace linalgebra;
    std::mt19937 gen(4321);
    std::uniform_int_distribution<long long> dist(-999, 999);

    LinearObject<false, long double, 10, 10> lo;
    for(std::size_t i = 1; i <= 10; ++i)
        for(std::size_t j = 1; j <= 10; ++j)
            lo[i][j] = static_cast<long double>(dist(gen));

    auto l1 = lo.subobject<3, 7>();
    auto l2 = l1.subobject<2, 2>();
    auto l3 = l2.subobject<4, 1>();

    auto obj3 = l3.to_object();
    for(std::size_t i = 1; i <= obj3.ranks()[0]; ++i)
        for(std::size_t j = 1; j <= obj3.ranks()[1]; ++j)
            EXPECT_EQ(l3[i][j], obj3[i][j]);

    //Comparing "benchmark" LO, constructed manually
    EXPECT_TRUE(l3.to_object() == obj3);
}

#include <gtest/gtest.h>
#include <cmath>
#include <limits>

#include "OsterLib/linalgebra/definitions.h"
// подставьте фактический заголовок с функторами (Sum/Sub/Multiply/GaussUpperTriangle/Determinant)

namespace AliceTests{

using Value = long double;

// ---------- вспомогательные ----------

// Заполнение матрицы построчно (индексация с 1, как в вашей библиотеке)
template<typename LO, typename SRC>
void Fill(LO& m, const SRC& src)
{
    constexpr std::size_t R = LO::ranks()[0];
    constexpr std::size_t C = LO::ranks()[1];
    for(std::size_t i = 1; i <= R; ++i)
        for(std::size_t j = 1; j <= C; ++j)
            m[i][j] = src[i-1][j-1];
}

// Относительное сравнение: EXPECT_NEAR с абсолютным допуском здесь бесполезен
void ExpectNearRel(Value a, Value b, Value rel = 1e-9L)
{
    Value tol = rel * std::max(std::abs(a), std::abs(b));
    EXPECT_NEAR(a, b, tol) << "a=" << a << " b=" << b;
}

// Масштаб матрицы — та же величина, что считает GaussUpperTriangle
template<typename LO>
Value ScaleOf(const LO& m)
{
    Value s = 0;
    for(std::size_t i = 1; i <= m.ranks()[0]; ++i)
        for(std::size_t j = 1; j <= m.ranks()[1]; ++j)
            s = std::max(s, std::abs(m[i][j]));
    return s;
}

// Ранг ступенчатой матрицы: идём по строкам, для каждой ищем первый
// столбец правее предыдущего пивота, где элемент значим относительно масштаба.
// Это зеркало внутренней логики GaussUpperTriangle.
template<typename LO>
std::size_t RankOfEchelon(const LO& u)
{
    const std::size_t rows = u.ranks()[0], cols = u.ranks()[1];
    Value tol = ScaleOf(u) * static_cast<Value>(std::max(rows, cols))
              * std::numeric_limits<Value>::epsilon();
    std::size_t col = 1, rank = 0;
    for(std::size_t r = 1; r <= rows; ++r){
        while(col <= cols && std::abs(u[r][col]) <= tol) ++col;
        if(col > cols) break;
        ++rank; ++col;
    }
    return rank;
}

// Все элементы строго ниже и строго левее каждого пивота должны быть ~0
template<typename LO>
void ExpectEchelonStructure(const LO& u)
{
    const std::size_t rows = u.ranks()[0], cols = u.ranks()[1];
    Value tol = ScaleOf(u) * static_cast<Value>(std::max(rows, cols))
              * std::numeric_limits<Value>::epsilon();
    std::size_t col = 1;
    for(std::size_t r = 1; r <= rows; ++r){
        while(col <= cols && std::abs(u[r][col]) <= tol) ++col;
        if(col > cols) break;
        for(std::size_t rr = r + 1; rr <= rows; ++rr)
            EXPECT_LE(std::abs(u[rr][col]), tol)
                << "element (" << rr << "," << col << ") below pivot is not zero";
    }
}

// ---------- 1. Столбец-пропуск: пивот правее диагонали ----------

// Catches: счётчик col. На матрице с нулевым вторым столбцом старый код
// ("строка i <-> столбец i") терял пивот третьего столбца.
TEST(GaussUpperTriangle, SkippedColumnYieldsCorrectEchelon)
{
    linalgebra::LinearObject<false, Value, 3, 3> a;
    const Value src[3][3] = {{0,2,3},{0,4,6},{5,1,2}};
    Fill(a, src);

    auto u = linalgebra::GaussUpperTriangle()(a);

    const Value expected[3][3] = {{5,1,2},{0,4,6},{0,0,0}};
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            EXPECT_NEAR(u[i][j], expected[i-1][j-1], 1e-12L)
                << "at (" << i << "," << j << ")";

    EXPECT_EQ(RankOfEchelon(u), 2u);
    ExpectEchelonStructure(u);
}

// Тот же сценарий в канонической форме: [[1,2,3],[0,0,4],[0,0,5]]
TEST(GaussUpperTriangle, ZeroMiddleColumnRank2)
{
    linalgebra::LinearObject<false, Value, 3, 3> a;
    const Value src[3][3] = {{1,2,3},{0,0,4},{0,0,5}};
    Fill(a, src);

    auto u = linalgebra::GaussUpperTriangle()(a);
    EXPECT_EQ(RankOfEchelon(u), 2u);
    ExpectEchelonStructure(u);
}

// ---------- 2. Знак определителя при перестановках ----------

// Catches: swap_views без отрицания опускаемой строки.
// Перестановка двух строк единичной матрицы: det = -1.
// На версии без negate-обмена произведение диагоналей даст +1.
TEST(GaussUpperTriangle, PermutationPreservesSign)
{
    linalgebra::LinearObject<false, Value, 3, 3> p;
    const Value src[3][3] = {{0,0,1},{0,1,0},{1,0,0}}; // I с обменом строк 1<->3
    Fill(p, src);

    ExpectNearRel(linalgebra::Determinant()(p), -1.0L);
}

// ---------- 3. Устойчивость: крошечный пивот ----------

// Catches: отсутствие частичного пивотинга.
// det([[e,1,0],[1,2,1],[0,1,2]]) = 3e - 2. При e = 1e-13 точное значение ≈ -2.
// Исключение без пивотинга даёт ≈ -1 (ошибка 100%): множитель 1/e = 1e13
// уничтожает младшие разряды. С пивотингом ошибка ~1e-16.
TEST(GaussUpperTriangle, TinyPivotStability)
{
    const Value e = 1e-13L;
    linalgebra::LinearObject<false, Value, 3, 3> a;
    const Value src[3][3] = {{e,1,0},{1,2,1},{0,1,2}};
    Fill(a, src);

    Value det = linalgebra::Determinant()(a);
    ExpectNearRel(det, 3.0L*e - 2.0L, 1e-12L);
}

// ---------- 4. Точность на целочисленных матрицах ----------

// det этой 5x5 = -2006142104 (точно, посчитано рациональной арифметикой).
// Catches: накопление ошибки округления в большом исключении.
TEST(GaussUpperTriangle, IntegerMatrixExactDeterminant)
{
    linalgebra::LinearObject<false, Value, 5, 5> b;
    const Value src[5][5] = {
        {64,-71,-93,90,-29},
        {-37,-42,-64,89,-73},
        {74,90,40,-77,52},
        {9,-91,-92,-76,-44},
        {-40,30,55,-93,44}};
    Fill(b, src);

    ExpectNearRel(linalgebra::Determinant()(b), -2006142104.0L);
}

// Перекрёстная проверка GAUSS и MINOR на 4x4 (точное значение -765)
TEST(Determinant, GaussAndMinorAgree)
{
    linalgebra::LinearObject<false, Value, 4, 4> c;
    const Value src[4][4] = {
        {1,-5,3,-8},
        {-7,8,-6,2},
        {9,-8,7,-3},
        {-8,-7,4,4}};
    Fill(c, src);

    ExpectNearRel(
        linalgebra::Determinant()(c),   // GAUSS по умолчанию
        linalgebra::Determinant().template operator()<decltype(c),
            linalgebra::Determinant::MINOR>(c),
        1e-9L);
    ExpectNearRel(linalgebra::Determinant()(c), -765.0L);
}

// ---------- 5. Вырожденные и нулевые случаи ----------

// Сингулярная матрица: det = 0, ранг 2
TEST(GaussUpperTriangle, SingularMatrix)
{
    linalgebra::LinearObject<false, Value, 3, 3> v;
    const Value src[3][3] = {{1,2,3},{2,4,6},{0,1,1}}; // v3 = 2*v1 - ... (ранг 2)
    Fill(v, src);

    auto u = linalgebra::GaussUpperTriangle()(v);
    EXPECT_EQ(RankOfEchelon(u), 2u);
    ExpectNearRel(linalgebra::Determinant()(v), 0.0L, 1e-12L);
}

// Нулевая матрица: ранний выход, результат — по-прежнему нули
TEST(GaussUpperTriangle, ZeroMatrixEarlyReturn)
{
    linalgebra::LinearObject<false, Value, 4, 4> z; // обнулён по умолчанию
    auto u = linalgebra::GaussUpperTriangle()(z);
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            EXPECT_EQ(u[i][j], Value(0));
    EXPECT_EQ(RankOfEchelon(u), 0u);
}

// ---------- 6. Прямоугольные матрицы ----------

// 3x5, ранг 2: две строки пропорциональны, третья независима
TEST(GaussUpperTriangle, WideMatrixRank)
{
    linalgebra::LinearObject<false, Value, 3, 5> a;
    const Value src[3][5] = {{1,2,3,4,5},{2,4,6,8,10},{1,1,1,1,1}};
    Fill(a, src);

    auto u = linalgebra::GaussUpperTriangle()(a);
    EXPECT_EQ(RankOfEchelon(u), 2u);
    ExpectEchelonStructure(u);
}

// 5x3, полный ранг 3: лишние строки внизу не портят пивоты
TEST(GaussUpperTriangle, TallMatrixFullRank)
{
    linalgebra::LinearObject<false, Value, 5, 3> a;
    const Value src[5][3] = {{1,0,0},{0,1,0},{0,0,1},{1,1,1},{2,1,0}};
    Fill(a, src);

    auto u = linalgebra::GaussUpperTriangle()(a);
    EXPECT_EQ(RankOfEchelon(u), 3u);
    ExpectEchelonStructure(u);
}

// ---------- 7. Линейная зависимость (конечная цель) ----------

// Набор v1=(1,2,3), v2=(2,4,6), v3=(0,1,1): зависим, ранг 2.
// Примечательно, что никакая пара здесь не пропорциональна.
TEST(GaussUpperTriangle, LinearDependenceOfVectors)
{
    linalgebra::LinearObject<false, Value, 3, 3> m;
    const Value src[3][3] = {{1,2,3},{2,4,6},{0,1,1}};
    Fill(m, src);
    EXPECT_EQ(RankOfEchelon(linalgebra::GaussUpperTriangle()(m)), 2u);
}

// Независимый набор: ранг равен числу векторов
TEST(GaussUpperTriangle, LinearIndependenceOfVectors)
{
    linalgebra::LinearObject<false, Value, 4, 4> m;
    for(std::size_t i = 1; i <= 4; ++i)
        for(std::size_t j = 1; j <= 4; ++j)
            m[i][j] = (i == j) ? Value(1) : Value(0);
    EXPECT_EQ(RankOfEchelon(linalgebra::GaussUpperTriangle()(m)), 4u);
}

// ---------- 8. Инвариант масштаба ----------

// Умножение матрицы на 1e-12 должно умножать det на (1e-12)^5 и не менять ранг.
// Catches: абсолютный epsilon вместо относительного порога — при мелком
// масштабе код начинал бы "занулять" легитимные элементы.
TEST(GaussUpperTriangle, ScaleInvariance)
{
    linalgebra::LinearObject<false, Value, 5, 5> b, bs;
    const Value src[5][5] = {
        {64,-71,-93,90,-29},
        {-37,-42,-64,89,-73},
        {74,90,40,-77,52},
        {9,-91,-92,-76,-44},
        {-40,30,55,-93,44}};
    Fill(b, src);
    for(std::size_t i = 1; i <= 5; ++i)
        for(std::size_t j = 1; j <= 5; ++j)
            bs[i][j] = src[i-1][j-1] * Value(1e-12L);

    Value det1 = linalgebra::Determinant()(b);
    Value det2 = linalgebra::Determinant()(bs);
    const Value k = Value(1e-12L);
    ExpectNearRel(det2, det1 * k*k*k*k*k, 1e-6L);
    EXPECT_EQ(RankOfEchelon(linalgebra::GaussUpperTriangle()(bs)), 5u);
}

// ---------- 9. Вход не мутирует; subobject не портит родителя ----------

TEST(GaussUpperTriangle, InputObjectUnchanged)
{
    linalgebra::LinearObject<false, Value, 3, 3> a;
    const Value src[3][3] = {{0,2,3},{0,4,6},{5,1,2}};
    Fill(a, src);

    (void)linalgebra::GaussUpperTriangle()(a);
    for(std::size_t i = 1; i <= 3; ++i)
        for(std::size_t j = 1; j <= 3; ++j)
            EXPECT_EQ(a[i][j], src[i-1][j-1]) << "input mutated";
}

// Гаусс на подматрице 8x8 большого объекта; параллельно — базовый тест
// вашего subobject из исходной сюиты
TEST(GaussUpperTriangle, WorksOnSubobject)
{
    linalgebra::LinearObject<false, Value, 10, 10> lo;
    std::mt19937 gen(42);
    std::uniform_int_distribution<long long> dist(-99, 99);

    Value snapshot[10][10];
    for(std::size_t i = 1; i <= 10; ++i)
        for(std::size_t j = 1; j <= 10; ++j){
            Value v = static_cast<Value>(dist(gen));
            lo[i][j]  = v;
            snapshot[i-1][j-1] = v;   // запоминаем до любых вызовов стратегий
        }

    auto lso = lo.subobject<2,2>();
    auto u = linalgebra::GaussUpperTriangle()(lso);

    EXPECT_EQ(RankOfEchelon(u), 8u);        // у случайной 8x8 ранг полный
    ExpectEchelonStructure(u);

    // родительский объект не пострадал (стратегия работает с копией)
    for(std::size_t i = 1; i <= 10; ++i)
        for(std::size_t j = 1; j <= 10; ++j)
            EXPECT_EQ(lo[i][j], snapshot[i-1][j-1])
                << "parent object mutated at (" << i << "," << j << ")";
}


} // namespace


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