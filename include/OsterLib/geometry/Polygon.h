#pragma once
#include <vector>
#include <cstdint>
#include "OsterLib/geometry/Line.h"
#include <future>
#include <algorithm>
#include <numeric>
#include <unordered_set>
#include <iostream>
#include "OsterLib/geometry/algorithms.h"
#include <cstdint>
#include <limits>
#include <span>
#include <ranges>
#include <future>
#include <algorithm>
#include <numeric>
#include <functional>
#include <thread>
#include "OsterLib/geometry/Polyline.h"
#include "OsterLib/geometry/Intersection.h"
#include "OsterLib/geometry/area.h"
#include "OsterLib/linalgebra/LinearObject.h"
#include <cassert>
#include "OsterLib/geometry/planar.h"

namespace geometry{
    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T>
    class BasicPolygon:public BasicGeometry<false,DIMENSIONS,Euclid>{
        BasicPolyline<DIMENSIONS,DOMAIN,VALUE_T> polyline_;
        using bounded_ids_t = std::array<std::pair<std::vector<uint64_t>,std::vector<uint64_t>>,DIMENSIONS>;
        bounded_ids_t bounds_;
        mutable double area_ = 0;
        mutable bool area_defined_ = false;
        mutable bool valid_defined_ = false;
        mutable bool is_valid_ = false;

        template<typename OTHER_VALUE_T>
        std::optional<std::tuple<uint64_t,int8_t>> sync_and_define_direction(const BasicPolygon<DIMENSIONS,DOMAIN,OTHER_VALUE_T>& other) const{
            if(other.number_vertices()<=2)
                return std::nullopt;
            std::size_t sz = vertices().size();
            uint64_t id_found = 0;
            bool found = false;
            auto& point = other.vertices().front();
            for(uint64_t i=0;i<sz;++i){
                if(vertices()[i]==point){
                    id_found=i;
                    found = true;
                    break;
                }
            }
            if(found){
                int8_t inc = 0;
                auto& next_point = *(other.vertices().begin()+1);
                uint64_t next_found;
                for(uint64_t i = (id_found+1)%number_vertices();i!=id_found && 
                        vertices()[i]==vertices()[id_found];i=(i+1)%number_vertices()){}
                if(vertices()[next_found]==next_point)
                    return std::make_tuple(id_found,1);
                for(uint64_t i = (id_found-1+number_vertices())%number_vertices();i!=id_found && 
                        vertices()[i]==vertices()[id_found];i=(i+1+number_vertices())%number_vertices()){}
                if(vertices()[next_found]==next_point)
                    return std::make_tuple(id_found,-1);
                return std::nullopt;
            }
            else return std::nullopt;
        }

        static uint64_t vertices_per_thread_;

        template<typename VALUE_T_POINT>
        void update_bounds_before_erase(uint64_t new_pos) noexcept{
            [this,&new_pos]<std::size_t... IS>(std::index_sequence<IS...>){
                auto inner = [this,&new_pos]<std::size_t FIRST,std::size_t... REST>(){
                    auto& min = bounds_[FIRST].first;
                    auto& max = bounds_[FIRST].second;
                    if(!min.empty()){
                        VALUE_T p = vertices()[new_pos].template get<FIRST>();
                        VALUE_T COORD_loc = vertices()[min.front()].template get<FIRST>();
                        if(COORD_loc==exec<Get,FIRST>(p)){
                            std::size_t last = min.size()-1;
                            for(uint64_t i = 0,j=i+1;i<last;++i,++j)
                                if(min[i]==new_pos)
                                    min[i]=min[j]-1;
                            min.pop_back();
                        }
                    }
                    if(!max.empty()){
                        VALUE_T p = vertices()[new_pos].template get<FIRST>();
                        VALUE_T COORD_loc = vertices()[max.front()].template get<FIRST>();
                        if(COORD_loc==exec<Get,FIRST>(p)){
                            std::size_t last = max.size()-1;
                            for(uint64_t i = 0,j=i+1;i<last;++i,++j)
                                if(max[i]==new_pos)
                                    max[i]=max[j]-1;
                            max.pop_back();
                        }
                    }
                };
                (inner.template operator()<IS>(),...);
            }(std::make_index_sequence<DIMENSIONS>());
        }

        template<typename VALUE_T_POINT>
        void update_bounds_after_insert(const Point<DOMAIN,DIMENSIONS,VALUE_T_POINT>& p,uint64_t new_pos) noexcept{
            [&]<std::size_t... IS>(std::index_sequence<IS...>){
                auto inner = [&]<std::size_t FIRST,std::size_t... REST>(){
                    auto& min = bounds_[FIRST].first;
                    auto& max = bounds_[FIRST].second;
                    if(!min.empty()){
                        VALUE_T COORD_loc = vertices()[min.front()].template get<FIRST>();
                        if(COORD_loc<exec<Get,FIRST>(p))
                            min.clear();
                        std::for_each(min.begin(),min.end(),[&new_pos](uint64_t& id){
                            if(id>=new_pos)
                                ++id;
                        });
                        if(COORD_loc<=exec<Get,FIRST>(p))
                            min.push_back(new_pos);
                    }
                    else min.push_back(new_pos);
                    if(!max.empty()){
                        VALUE_T COORD_loc = vertices()[max.front()].template get<FIRST>();
                        if(COORD_loc>exec<Get,FIRST>(p))
                            max.clear();
                        std::for_each(max.begin(),max.end(),[&new_pos](uint64_t& id){
                            if(id>=new_pos)
                                ++id;
                        });
                        if(COORD_loc>=exec<Get,FIRST>(p))
                            max.push_back(new_pos);
                    }
                    else max.push_back(new_pos);
                };
                (inner.template operator()<IS>(),...);
            }(std::make_index_sequence<DIMENSIONS>());
        }
        std::vector<BasicPolygon> cut_impl(
            const BasicPolyline<DIMENSIONS,DOMAIN,VALUE_T>& polyline,
            bool left_forward
            ) const noexcept{
                
            std::vector<BasicPolygon> result;
            std::vector<Intersection<DOMAIN,DIMENSIONS>> turns = exec<Intersections,DIMENSIONS>(*this,polyline);
            print(turns);
            std::vector<Intersection<DOMAIN,DIMENSIONS>> by_coord_turns(turns);
            print(by_coord_turns);
            std::function<bool(const Intersection<DOMAIN,DIMENSIONS>&,
                    const Intersection<DOMAIN,DIMENSIONS>&)> comp=
            [&left_forward](const Intersection<DOMAIN,DIMENSIONS>& lhs,
                        const Intersection<DOMAIN,DIMENSIONS>& rhs){
                return lhs.first_elem_id()<rhs.first_elem_id();
            };
            // if(clockwise)
            //     comp = [&left_forward](const Intersection<DOMAIN,DIMENSIONS>& lhs,
            //             const Intersection<DOMAIN,DIMENSIONS>& rhs){
            //         if(!left_forward){
            //             if(std::abs(exec<Get,1>(lhs.point())-exec<Get,1>(rhs.point()))< \
            //                 std::numeric_limits<VALUE_T>::epsilon())
            //                 return (exec<Get,0>(lhs.point())<exec<Get,0>(rhs.point()));
            //             else return exec<Get,1>(lhs.point())<exec<Get,1>(rhs.point());
            //         }
            //         else{
            //             if(std::abs(exec<Get,1>(lhs.point())-exec<Get,1>(rhs.point()))< \
            //                 std::numeric_limits<VALUE_T>::epsilon())
            //                 return (exec<Get,0>(lhs.point())>exec<Get,0>(rhs.point()));
            //             else return exec<Get,1>(lhs.point())>exec<Get,1>(rhs.point());
            //         }
            //     };
            // else{
            //     comp = [&left_forward](const Intersection<DOMAIN,DIMENSIONS>& lhs,
            //                     const Intersection<DOMAIN,DIMENSIONS>& rhs){
            //         if(!left_forward){
            //             if(std::abs(exec<Get,1>(lhs.point())-exec<Get,1>(rhs.point()))< \
            //                 std::numeric_limits<VALUE_T>::epsilon())
            //                 return (exec<Get,0>(lhs.point())>exec<Get,0>(rhs.point()));
            //             else return exec<Get,1>(lhs.point())>exec<Get,1>(rhs.point());
            //         }
            //         else{
            //             if(std::abs(exec<Get,1>(lhs.point())-exec<Get,1>(rhs.point()))< \
            //                 std::numeric_limits<VALUE_T>::epsilon())
            //                 return (exec<Get,0>(lhs.point())<exec<Get,0>(rhs.point()));
            //             else return exec<Get,1>(lhs.point())<exec<Get,1>(rhs.point());
            //         }
            //     };
            // }
            std::sort(by_coord_turns.begin(),by_coord_turns.end(),comp);
            std::vector<std::vector<uint64_t>> pgs_turns;
            std::vector<std::vector<uint64_t>> pgs_turns_in_process;
            pgs_turns_in_process.reserve(5);
            int8_t inc = 1;//increment<CLOCKWISE>(polyline[first],polyline[second],left_forward);
            int8_t point_id = 1;
            // if(!left_forward)
            //     point_id = 1;
            // else
            //     point_id = 0;
            print(by_coord_turns);
            for(uint64_t first = 0, second=first+1;first<turns.size();
                first+=2,second+=2)
            {
                uint64_t turn_id_1 = define_turn_id(turns,by_coord_turns[first]);
                uint64_t turn_id_2 = define_turn_id(turns,by_coord_turns[second]);
                const Intersection<DOMAIN,DIMENSIONS>& turn_1 = turns[turn_id_1];
                const Intersection<DOMAIN,DIMENSIONS>& turn_2 = turns[turn_id_2];
                if((turn_id_2+inc+turns.size())%turns.size()==turn_id_1){
                    std::cout<<"new polygon detected"<<std::endl;
                    pgs_turns.emplace_back().push_back(turn_id_1);
                    pgs_turns.back().push_back(turn_id_2);
                    print(turn_1.point(),"inserted openning point");
                    print(turn_2.point(),"inserted closing point");
                    std::cout<<"polygon completed"<<std::endl;
                }
                else if(!pgs_turns_in_process.empty() && !pgs_turns_in_process.back().empty()){
                    if((turn_id_2+inc+turns.size())%turns.size()==pgs_turns_in_process.back().front())
                    {
                        pgs_turns.emplace_back(pgs_turns_in_process.back());
                        pgs_turns.back().push_back(turn_id_1);
                        pgs_turns.back().push_back(turn_id_2);
                        print(turn_1.point(),"inserted openning point");
                        print(turn_2.point(),"inserted closing point");
                        pgs_turns_in_process.pop_back();
                        std::cout<<"polygon completed"<<std::endl;
                    }
                    else if( pgs_turns_in_process.back().back()==(turn_id_1-1+turns.size())%turns.size()){
                        pgs_turns_in_process.back().push_back(turn_id_1);
                        pgs_turns_in_process.back().push_back(turn_id_2);
                        print(turn_1.point(),"inserted openning point");
                        print(turn_2.point(),"inserted closing point");
                    }
                    else{
                        std::cout<<"new polygon detected"<<std::endl;
                        pgs_turns_in_process.emplace_back().push_back(turn_id_1);
                        pgs_turns_in_process.back().push_back(turn_id_2);
                        print(turn_1.point(),"inserted openning point");
                        print(turn_2.point(),"inserted closing point");
                    }
                }
                else{
                    std::cout<<"new polygon detected"<<std::endl;
                    pgs_turns_in_process.emplace_back().push_back(turn_id_1);
                    pgs_turns_in_process.back().push_back(turn_id_2);
                    print(turn_1.point(),"inserted openning point");
                    print(turn_2.point(),"inserted closing point");
                }
                //искать пары и записывать для каждого полигона
                //затем линейно пройтись first до second по вершинам сегментов и составить последовательно полигоны
            }
            
            for(const auto& pg_turns:pgs_turns){
                std::cout<<"new polygon"<<std::endl;
                BasicPolygon& new_pg = result.emplace_back();
                for(uint64_t i=0;i<pg_turns.size();++i){
                    //открывающий
                    if(i%2==0){
                        print(turns[pg_turns[i]].point(),"inserted vertice");
                        new_pg.append(turns[pg_turns[i]].point());
                    }
                    else{
                        print(turns[pg_turns[i]].point(),"inserted vertice");
                        new_pg.append(turns[pg_turns[i]].point());
                        uint64_t this_seg = (turns[pg_turns[i]].first_elem_id()+point_id)%number_vertices();
                        uint64_t next_i = (i+1+pg_turns.size())%pg_turns.size();
                        uint64_t next_seg = (turns[pg_turns[next_i]].\
                                first_elem_id()+point_id)%number_vertices();
                        for(uint64_t j = this_seg;
                            j!=next_seg;
                            j=(j+inc+this->number_vertices())%this->number_vertices())
                        {
                            if(this->vertices().at(j)!=new_pg.vertices().back()){
                                print(this->vertices().at(j),"inserted vertice");
                                new_pg.append(this->vertices().at(j));
                            }
                        }
                    }
                }
            }
            return result;
        }

        template<typename OTHER_VALUE_T>
        bool bounds_equal(const BasicPolygon<DIMENSIONS,DOMAIN,OTHER_VALUE_T>& other) const{
            return [&]<std::size_t... IS>(std::index_sequence<IS...>){
                auto inner = [&]<std::size_t FIRST>(){
                    auto& min = bounds_[FIRST].first;
                    auto& max = bounds_[FIRST].second;
                    auto& other_min = other.bounds_[FIRST].first;
                    auto& other_max = other.bounds_[FIRST].second;
                    if(!min.empty()){
                        if(other_min.empty())
                            return false;
                        VALUE_T this_coord = vertices()[min.front()].template get<FIRST>();
                        OTHER_VALUE_T other_coord = other.vertices()[other_min.front()].template get<FIRST>();
                        if(this_coord!=other_coord)
                            return false;
                    }
                    else{
                        if(!other_min.empty())
                            return false;
                    }
                    if(!max.empty()){
                        if(other_max.empty())
                            return false;
                        VALUE_T this_coord = vertices()[max.front()].template get<FIRST>();
                        OTHER_VALUE_T other_coord = other.vertices()[other_max.front()].template get<FIRST>();
                        if(this_coord!=other_coord)
                            return false;
                    }
                    else{
                        if(!other_max.empty())
                            return false;
                    }
                    return true;
                };
                return (inner.template operator()<IS>() && ...);
            }(std::make_index_sequence<DIMENSIONS>());
        }
        uint64_t define_turn_id(
            const std::vector<Intersection<DOMAIN,2>>& turns,
            const Intersection<DOMAIN,2>& ti) const noexcept{
            uint64_t result = std::lower_bound(turns.begin(),turns.end(),ti,
                [](const Intersection<DOMAIN,2>& t,const Intersection<DOMAIN,2>& turn)
            {
                return t.first_elem_id()<turn.first_elem_id();
            }) - turns.begin();
            return result;
        }

        public:
        BasicPolygon()=default;
        BasicPolygon(const BasicPolygon& other):
            polyline_(other.polyline_),
            area_defined_(other.area_defined_),
            valid_defined_(other.valid_defined_),
            area_(other.area_),
            is_valid_(other.is_valid_),
            bounds_(other.bounds_){}
        BasicPolygon(BasicPolygon&& other) noexcept:
            polyline_(std::move(other.polyline_)),
            area_defined_(other.area_defined_),
            valid_defined_(other.valid_defined_),
            area_(other.area_),
            is_valid_(other.is_valid_),
            bounds_(other.bounds_){}
        BasicPolygon& operator=(const BasicPolygon& other){
            if(this!=&other){
                polyline_=other.polyline_;
                area_defined_ = other.area_defined_;
                valid_defined_ = other.valid_defined_;
                area_ = other.area_;
                is_valid_ = other.is_valid_;
                bounds_ = other.bounds_;
            }
            return *this;
        }
        BasicPolygon& operator=(BasicPolygon&& other){
            if(this!=&other){
                polyline_=std::move(other.polyline_);
                area_defined_ = other.area_defined_;
                valid_defined_ = other.valid_defined_;
                area_ = other.area_;
                is_valid_ = other.is_valid_;
                bounds_ = std::move(other.bounds_);
            }
            return *this;
        }
        bool operator==(const BasicPolygon& other) const noexcept{
            return this == &other ||
                (polyline_.number_vertices()==other.polyline_.number_vertices() &&
                is_valid()==other.is_valid() &&
                area()==other.area() &&
                perimeter()==other.perimeter() &&
                bounds_ == other.bounds_);
        }
        std::optional<double> area() const noexcept{
            if(area_defined_)
                return area_;
            else{
                if(is_valid()){
                    area_defined_ = false;
                    return std::nullopt;
                }
                area_defined_ = true;
                area_ = exec<Area,DIMENSIONS>(*this);
                return area_;
            }
        }
        std::optional<double> perimeter() const noexcept{
            auto result = polyline_.length();
            if(result==0)
                return 0;
            return result + 
                exec<Distance,3>(vertices().back(),vertices().front());
        }
        bool is_valid() const noexcept{
            if(valid_defined_)
                return is_valid_;
            else{
                valid_defined_ = true;
                if(polyline_.number_vertices()<3){
                    is_valid_ = false;
                    return is_valid_;
                }
                else{
                    //if self-intersections are not allowed
                    uint64_t last_segment = polyline_.number_vertices()-1;
                    while(last_segment>1 &&
                        (vertices()[last_segment]==
                        vertices()[(last_segment-1+
                        polyline_.number_vertices())%polyline_.number_vertices()] || 
                        vertices()[last_segment] == vertices()[0]))
                    {
                        --last_segment;
                    }
                    if(last_segment<2){
                        is_valid_ = false;
                        return is_valid_;
                    }
                    uint64_t first_segment = 0;
                    while(first_segment<last_segment && 
                        vertices()[first_segment]==
                            vertices()[first_segment+1])
                        ++first_segment;
                    for(uint64_t i=first_segment;i<=last_segment;++i){
                        while(i<=last_segment && vertices()[i]==vertices()[i+1])
                            ++i;
                        if(i>last_segment)
                            break;
                        uint64_t j_last = last_segment;
                        if(i==first_segment)
                            --j_last;
                        uint64_t j = i+2;
                        while(j<=j_last && vertices()[i+1]==vertices()[j])
                            ++j;
                        if(j>j_last)
                            break;
                        Line init_line(vertices()[i],vertices()[i+1]);
                        for(;j<=j_last;++j){
                            while(j<=last_segment && 
                                    (vertices()[j]==vertices()[(j+1)%polyline_.number_vertices()]))/* ||
                                    vertices()[j]==vertices()[j-1]))*/
                                ++j;
                            if(j>last_segment)
                                break;
                            else{
                                if(init_line.intersects(Line(vertices()[j],vertices()[(j+1)%polyline_.number_vertices()]))){
                                    is_valid_ = false;
                                    return is_valid_;
                                }
                                else continue;
                            }
                        }
                    }
                    is_valid_ = true;
                    return is_valid_;
                }
            }
        }
        void append(Point<Euclid,2> coord) noexcept{
            if(!vertices().empty()){
                if(vertices().back()!=coord &&
                    vertices().front()!=coord)
                {
                    area_defined_ = false;
                    valid_defined_ = false;
                }
            }
            else{
                area_defined_ = false;
                valid_defined_ = false;
            }
            polyline_.append(std::move(coord));
            update_bounds_after_insert(coord,polyline_.number_vertices());
        }
        template<typename OTHER_VALUE_T>
        void insert(uint64_t coord_id,Point<DOMAIN,DIMENSIONS,OTHER_VALUE_T> coord) noexcept{
            if(coord_id>=polyline_.number_vertices())
                append(coord);
            else{
                if(vertices()[(coord_id-1+polyline_.number_vertices())%
                    polyline_.number_vertices()]!=coord &&
                vertices()[(coord_id+1)%polyline_.number_vertices()]!=coord)
                {
                    area_defined_ = false;
                    valid_defined_ = false;
                }
                polyline_.insert(coord_id,coord);
                update_bounds_after_insert(coord,coord_id);
            }
        }
        void erase(uint32_t coord_id) noexcept{
            if(vertices().empty())
                return;
            uint64_t erased_id = coord_id>=polyline_.number_vertices()?polyline_.number_vertices()-1:coord_id;
            update_bounds_before_erase(erased_id);
            valid_defined_ = false;
            area_defined_ = false;
            polyline_.erase(erased_id);
        }
        size_t number_vertices() const noexcept{
            return polyline_.number_vertices();
        }
        const std::vector<Point<DOMAIN,DIMENSIONS,VALUE_T>>& vertices() const noexcept{
            return polyline_.vertices();
        }

        bool point_inside(const Point<Euclid,2>& point,
                uint32_t max_threads = std::thread::hardware_concurrency()) const noexcept;
        std::vector<BasicPolygon> intersection(const BasicPolygon& other) const noexcept;

        bool is_plane() const{
            return exec<Planar>(*this);
        }

        template<typename OTHER_VALUE_T>
        std::vector<BasicPolygon> cut(
            const Line<DIMENSIONS,DOMAIN,OTHER_VALUE_T>& line
            ) const noexcept;
        
        template<std::size_t OTHER_DIMENSIONS,typename OTHER_VALUE_T>
        std::vector<BasicPolygon> clip(
            const Line<OTHER_DIMENSIONS,DOMAIN,OTHER_VALUE_T>& line,
            bool left_forward
            ) const noexcept
        {
            BasicPolyline<OTHER_DIMENSIONS,DOMAIN,OTHER_VALUE_T> polyline;
            polyline.append(line.first());
            polyline.append(line.second());
            return clip(polyline,left_forward);
        }

        template<std::size_t OTHER_DIMENSIONS,typename OTHER_VALUE_T>
        std::vector<BasicPolygon> clip(
            const BasicPolyline<OTHER_DIMENSIONS,DOMAIN,OTHER_VALUE_T>& polyline,
            bool left_forward
            ) const noexcept
        {
            std::vector<BasicPolygon<DIMENSIONS,DOMAIN,VALUE_T>> result;
            //firstly define the coplanarity of Line and Polygon
            //if planar - define the increment for Polygon
            if constexpr(DIMENSIONS==2 && OTHER_DIMENSIONS==2){
                return cut_impl(polyline,left_forward);
                // const geometry::Point<DOMAIN,DIMENSIONS,VALUE_T>& first = polyline.first();
                // const geometry::Point<DOMAIN,DIMENSIONS,VALUE_T>& second = polyline.second();
                // bool dy_positive = first.template get<1>()<second.template get<1>();
                // bool dy_zero = first.template get<1>()==second.template get<1>();
                // bool dx_positive = first.template get<0>()<second.template get<0>();
                // bool dx_zero = first.template get<0>()==second.template get<0>();
                // Line<2,DOMAIN,VALUE_T> seg;
                // if(dy_positive)
                //     seg = Line(first,second);
                // else{
                //     if(dy_zero && dx_positive)
                //         seg = Line(make_point<DOMAIN>(first.template get<0>(),first.template get<1>()),make_point<DOMAIN>(second.template get<0>(),second.template get<1>()));
                //     else{
                //         seg = Line(make_point<DOMAIN>(second.template get<0>(),second.template get<1>()),
                //             make_point<DOMAIN>(first.template get<0>(),first.template get<1>()));
                //         left_forward = !left_forward;
                //     }   
                // }
                // return cut_impl(seg,left_forward);
            }
            else{
                if(!polyline.is_planar() || !is_plane())
                    return {*this};
                else{
                    return cut_impl(polyline,left_forward);
                }
            }
        }
        template<typename OTHER_VALUE_T>
        bool equivalent(const BasicPolygon<DIMENSIONS,DOMAIN,OTHER_VALUE_T>& other,bool multithread) const noexcept{
            // uint64_t number_threads = polyline_.number_vertices()/vertices_per_thread_;
            if(!bounds_equal(other))
                return false;
            else{
                std::optional<std::tuple<uint64_t,int8_t>> found_id_and_inc = other.sync_and_define_direction(*this);
                if(found_id_and_inc.has_value())
                    return false;
                else{
                    int8_t other_inc = std::get<1>(found_id_and_inc.value());
                    uint64_t j_start = std::get<0>(found_id_and_inc.value());
                    uint64_t last = number_vertices()-1;
                    for(uint64_t i = 0, j = j_start;
                        i<=last;++i,j=(j+other_inc+other.polyline_.number_vertices())%other.polyline_.number_vertices())
                    {
                        uint64_t j_loc = (j+other_inc+other.polyline_.number_vertices())%other.polyline_.number_vertices();
                        uint64_t i_loc = (i+1+polyline_.number_vertices())%polyline_.number_vertices();
                        while(other.vertices()[j]==other.vertices()[j_loc]){
                            j=(j+other_inc+other.polyline_.number_vertices())%other.polyline_.number_vertices();
                            j_loc = (j+other_inc+other.polyline_.number_vertices())%other.polyline_.number_vertices();
                        }
                        while(vertices()[i]==vertices()[i_loc] && i<last){
                            ++i;
                            ++i_loc;
                        }
                        if(vertices()[i]!=other.vertices()[j])
                            return false;
                        continue;
                    }
                    return true;
                }
            }
        }
    };

    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
    std::vector<Intersection<Euclid,2>> intersections(
            const BasicPolygon<DIMENSIONS,DOMAIN,VALUE_T1> pg, 
            const Line<DIMENSIONS,DOMAIN,VALUE_T2>& cut_line)
    {
        std::vector<Intersection<Euclid,2>> result;
        for(uint64_t i = 0;i<pg.number_vertices();++i){
            auto& first = pg.vertices()[i];
            auto& second = pg.vertices()[(i+1)%pg.number_vertices()];
            if(geometry::intersects(first,second,
                cut_line.first(),cut_line.second())){
                if(auto found = cut_line.intersection(Line(first.lon_,first.lat_,second.lon_,second.lat_));
                    found.has_value()){
                    Point<Euclid,2> coord{found.value().first,found.value().second};
                    if(!result.empty()){
                        if(result.back().point()!=coord && result.front().point()!=coord)
                            result.push_back(Intersection(coord,i,0));
                        else continue;
                    }
                    else result.push_back(Intersection(coord,i,0));
                }
                else continue;
            }
            else continue;
        }
        std::sort(result.begin(),result.end(),
            [](const Intersection<DOMAIN,2>& lhs,const Intersection<DOMAIN,2>& rhs)
        {
            return lhs.first_elem_id()<rhs.first_elem_id();
        });
        return result;
    }
    template<std::size_t PG_DIMENSIONS,std::size_t PL_DIMENSIONS,
        typename VALUE_T1,typename VALUE_T2>
    std::vector<Intersection<Euclid,
        osterlib::Max<PG_DIMENSIONS,PL_DIMENSIONS>::value>> intersections(
        const BasicPolygon<PG_DIMENSIONS,Euclid,VALUE_T1> pg,
        const BasicPolyline<PL_DIMENSIONS,Euclid,VALUE_T2>& cut_polyline)
    {
        constexpr std::size_t intersections_dim = 
            osterlib::Max<PG_DIMENSIONS,PL_DIMENSIONS>::value;
        std::vector<Intersection<Euclid,intersections_dim>> result;
        for(uint64_t i = 0;i<pg.number_vertices();++i){
            auto& first = pg.vertices()[i];
            auto& second = pg.vertices()[(i+1)%pg.number_vertices()];
            auto found = exec<Intersections,intersections_dim>(cut_polyline,Line(first,second));
            for(uint64_t intersection = 0;
                intersection<found.size();
                ++intersection)
            {
                if(!result.empty()){
                    if(result.back().point()!=found[intersection].point() && 
                        result.front().point()!=found[intersection].point())
                        result.push_back(found[intersection]);
                    else continue;
                }
                else result.push_back(found[intersection]);
            }
        }
        std::sort(result.begin(),result.end(),
            [](const Intersection<Euclid,intersections_dim>& lhs,
                    const Intersection<Euclid,intersections_dim>& rhs)
        {
            return lhs.first_elem_id()<rhs.first_elem_id();
        });
        return result;
    }
    template<typename VALUE_T>
    long double area(const BasicPolygon<2,Euclid,VALUE_T>& pg) noexcept{
        long double result = 0;
        if(pg.number_vertices()<3)
            return result;
        auto sz = pg.number_segments();
        for(uint64_t i = 0,j=i+1;i<sz;++i,++j)
            result+=pg.vertices()[j].template get<1>()*pg.vertices()[i].template get<0>()-
                    pg.vertices()[j].template get<0>()*pg.vertices()[i].template get<1>();
        result+=pg.vertices().front().template get<1>()*pg.vertices().back().template get<0>()-
                    pg.vertices().front().template get<0>()*pg.vertices().back().template get<1>();
        return result/2.;
    }

    template<typename VALUE_T>
    void print(const BasicPolygon<2,Euclid,VALUE_T>& pg){
        std::cout<<"outer: ";
        if(!pg.vertices().empty()){
            for(auto& vertice:pg.vertices())
                print(vertice);
        }
        else std::cout<<"NaN";
        std::cout<<std::endl;
    }

    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T= long double>
    using Polygon = BasicPolygon<DIMENSIONS,DOMAIN,VALUE_T>;

    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
    bool equivalent(const BasicPolygon<DIMENSIONS,DOMAIN,VALUE_T1>& first,
                const BasicPolygon<DIMENSIONS,DOMAIN,VALUE_T1>& second,bool multithread)
    {
        return first.equivalent(second,multithread);
    }
}
#include "OsterLib/linalgebra/Strategy.h"
namespace geometry{
    template<uint64_t DIM,typename DOMAIN,typename VALUE_T>
    bool planar(const BasicPolygon<DIM,DOMAIN,VALUE_T>& pg){
        if constexpr(DIM==2)
            return true;
        else {
            if constexpr (std::is_same_v<DOMAIN,Euclid>){
                if(pg.number_vertices()<4)
                    return true;
                //@todo
                //reinterpret get<1> as linalgebra[1] by view
                linalgebra::Vector<DIM,true,VALUE_T> v1(
                    linalgebra::as_vector(pg.vertices()[0].data()));
                linalgebra::Vector<DIM,true,VALUE_T> v2(
                    linalgebra::as_vector(pg.vertices()[1].data()));
                auto normal = linalgebra::OuterProduct()(v1,v2);
                for(uint64_t i=2;pg.number_vertices();++i){
                        linalgebra::Vector<DIM,true,VALUE_T> vector(
                            linalgebra::as_vector(pg.vertices()[i].data()));
                    if(linalgebra::InnerProduct()(normal,vector)!=0)
                        return false;
                }
                return true;
            }
            else{
                static_assert(false);
                return false;
            }
        }
    }
    template<std::size_t DIM1,std::size_t DIM2,
        typename VALUE_T1,typename VALUE_T2,typename DOMAIN>
    bool coplanar(const BasicPolygon<DIM1,VALUE_T1,DOMAIN>& pg1,
            const BasicPolygon<DIM2,VALUE_T2,DOMAIN>& pg2)
    {
        return exec<Coplanar>(pg1,pg2);
    }
}