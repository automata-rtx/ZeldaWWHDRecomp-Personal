// Included in the server extraction after the ordinary dispatch services.
// Keep their vtables for every other case. Only geometry and the game
// callback need a typed actor view in the lesson.
static bool lessonActive;
// No background, pushes or puzzle actors. All pairs reach narrow phase.
static void ccsT60_saveArea(cCcD_DivideArea*) {}
static void ccsT60_restoreArea(cCcSState*,decltype(getShapeAttr)*) {}
void cCcSState::CalcArea() {}
void cCcSState::ChkCo() {}
extern "C" void wwhd_fork_link_light(unsigned,float*) { std::abort(); }
extern "C" void wwhd_fork_harp_light(unsigned,float*) { std::abort(); }
extern "C" void wwhd_fork_room_light(unsigned) { std::abort(); }
extern "C" void wwhd_fork_held_light() { std::abort(); }
bool lessonCross(u32 capsule,u32 cylinder,cXyz* point);
void lessonHit(u32 at,u32 tg);
template<class R, class... Args> static R lessonVirtual(u32 code, Args... args) {
    if (lessonActive) {
        auto a=std::make_tuple(args...);
        if constexpr (sizeof...(Args)==3)
            return lessonCross(gabi::ea(std::get<0>(a))+0x20,gabi::ea(std::get<1>(a))+0x20,std::get<2>(a));
        if constexpr (sizeof...(Args)==12)
            lessonHit(gabi::ea(std::get<3>(a)),gabi::ea(std::get<4>(a)));
    }
    return fixtureVirtual<R>(code,args...);
}
#undef call_ptr
#define call_ptr lessonVirtual
