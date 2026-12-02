#pragma once

#include <array>
#include <chrono>
#include <future>
#include <tuple>
#include <type_traits>
#include <vector>

#include <limits.h>
#include <stddef.h>
#include <stdio.h>

namespace sunder {

/* General utilities */

namespace __impl {

/* A constexpr bitset.
 *
 * Unlike std::bitset, this bitset can be used completely at compile time!
 * Making it very useful for our use case. It needs to be extended/optomized for
 * our specific use-case more (TODO(c)) and only functions as a generic bitset
 * currently.
 */
template<size_t size>
struct Bitset {
    std::array<unsigned char, (size / CHAR_BIT) + 1> bits;
    static constexpr char extra =
        (1 << (size - ((size / CHAR_BIT) * CHAR_BIT))) - 1;

    constexpr Bitset(): bits{0} {}
    constexpr Bitset(Bitset<size>&& bit): bits{bit.bits} {}
    constexpr Bitset(Bitset<size>& bit): bits{bit.bits} {}
    constexpr Bitset(const Bitset<size>& bit): bits{bit.bits} {}
    constexpr Bitset(const Bitset<size>&& bit): bits{bit.bits} {}

    template<typename... value_t>
    constexpr Bitset(value_t&&... value);

    constexpr Bitset<size>& operator =(const Bitset<size> other) {
        bits = other.bits;
        return *this;
    }

    constexpr bool get(size_t index) const {
        return bits[(index / 8)] & (1 << (index % 8));
    }

    constexpr void set(size_t index, bool val = true);

    /* Subset.
     *
     * Checks to see if the left bitset is contained within the right bitset.
     */
    constexpr bool operator <=(Bitset<size> other) const;

    constexpr Bitset<size> operator ~() const;
    constexpr Bitset<size> operator |(Bitset<size> other) const;
    constexpr Bitset<size> operator &(Bitset<size> other) const;
    constexpr bool operator ==(Bitset<size> other) const;
    constexpr bool operator !=(Bitset<size> other) const {
        return !(*this == other);
    }
};

template<>
struct Bitset<0> {
    constexpr Bitset() {}
    constexpr Bitset(Bitset<0>&&)  {}
    constexpr Bitset(Bitset<0>&) {}
    constexpr Bitset(const Bitset<0>&) {}
    constexpr Bitset(const Bitset<0>&&) {}

    constexpr Bitset<0>& operator =(const Bitset<0>) { return *this; }
    constexpr operator bool() const { return false; }
    constexpr Bitset<0> operator ~() const { return *this; }
    constexpr Bitset<0> operator &(Bitset<0>) const { return *this; }
    constexpr Bitset<0> operator |(Bitset<0>) const { return *this; }
    constexpr bool operator <=(Bitset<0>) const { return true; }
    constexpr bool operator ==(Bitset<0>) const { return true; }
    constexpr bool operator !=(Bitset<0>) const { return false; }
};

/* Represents a type as a value.
 *
 * This allows us to perform a *lot* of magic with metaprogramming, but in our
 * use case it does not see much action outside of tuple iterators.
 */
template<typename type_t>
struct Type {
    using type = type_t;
};

/* Represents a list of types.
 *
 * This structure behaves as a type-value array/tuple/set.
 */
template<typename... types_t>
struct Set {
    static constexpr size_t length = sizeof...(types_t);
    using type = std::tuple<Type<types_t>...>;
    using tuple = std::tuple<types_t...>;

    template<size_t index>
    using at = typename std::tuple_element<index, tuple>::type;

    template<typename type_t>
    static constexpr size_t index_of() {
        return index_of_impl<0, type_t>();
    }

    template<template<typename type_t> typename wrap_t>
    constexpr auto map() const {
        if constexpr (length == 0) {
            return Set<>{};
        } else {
            return map_impl<wrap_t>(std::make_index_sequence<length>());
        }
    }

    template<typename fn_t>
    constexpr void for_each(fn_t&& fn) {
        for_each_impl<0>(std::forward<fn_t>(fn));
    }

    template<typename type_t>
    constexpr bool contains() const {
        if constexpr (length == 0) {
            return false;
        } else {
            return contains_impl<type_t>(std::make_index_sequence<length>());
        }
    }

    template<typename... other_t>
    constexpr Bitset<sizeof...(other_t)> subset_of(Set<other_t...> set) const {
        if constexpr (length == 0 || sizeof...(other_t) == 0) {
            (void)set;
            return Bitset<length>{};
        } else {
            return subset_of_impl(
                set,
                std::make_index_sequence<sizeof...(other_t)>());
        }
    }

private:
    template<size_t index, typename type_t>
    static constexpr size_t index_of_impl() {
        if constexpr (std::is_same_v<type_t, at<index>>) {
            return index;
        } else {
            return index_of_impl<index + 1, type_t>();
        }
    }

    template<template<typename type_t> typename wrap_t, size_t... index>
    constexpr auto map_impl(std::index_sequence<index...>) const {
        return Set<wrap_t<at<index>>...>();
    }

    template<size_t index, typename fn_t>
    constexpr void for_each_impl(fn_t&& fn) {
        if constexpr (index < length) {
            std::forward<fn_t>(fn)(Type<at<index>>{}, index);
            for_each_impl<index + 1>(std::forward<fn_t>(fn));
        }
    }

    template<typename type_t, size_t... index>
    constexpr auto contains_impl(std::index_sequence<index...>) const {
        return (... || std::is_same_v<at<index>, type_t>);
    }

    template<typename... other_t, size_t... index>
    constexpr auto subset_of_impl(Set<other_t...>,
                                  std::index_sequence<index...>) const {
        return Bitset<sizeof...(other_t)>(
            contains<typename Set<other_t...>::template at<index>>()...);
    }
};

} // namespace __impl

/* Common types */

#define define_set_alias(NAME)                  \
    template<typename... types_t>               \
    struct NAME: __impl::Set<types_t...> {}

/** A set of component types.
 *
 * Used to describe the components available to a Scene.
 *
 * Note: This is only used to be passed into the Scene constructor.
 */
define_set_alias(Components);

/** A set of system types.
 *
 * Used to describe the systems to run in a Scene. All system structures must
 * use `sunder_require` in their definition.
 *
 * Note: This is only used to be passed into the Scene constructor.
 */
define_set_alias(Systems);

/** A set of tag types.
 *
 * Used to describe the tags available to a Scene. Tags are a degenerate case of
 * a component, it has no size or allocation overhead (stores no data), but
 * marks entities with some property.
 *
 * Note: This is only used to be passed into the Scene constructor.
 */
define_set_alias(Tags);

/** A set of components to be read.
 *
 * Used to describe the components available for this system to read.
 *
 * Note: This is only used with `sunder_require`.
 */
define_set_alias(Read);

/** A set of components to be written.
 *
 * Used to describe the components available for this system to write.
 *
 * Note: This is only used with `sunder_require`.
 */
define_set_alias(Write);

/** A set of systems to depend on.
 *
 * Used to describe the systems which must have already been run before this
 * system can be executed.
 *
 * Note: This is only used with `sunder_require`.
 */
define_set_alias(Depend);

#undef define_set_alias

/** Used within a System structure to make it usable.
 *
 * Systems which are used with Sunder must contain this macro publically within
 * their definition.
 *
 * \code{.cpp}
 * struct MySystem {
 *   sunder_require(sunder::Read<>(),
 *                  sunder::Write<>(),
 *                  sunder::Depend<>(),
 *                  sunder::Tags<>());
 *
 *   template<typename scene_t>
 *   int exec(scene_t& scene) {
 *     // ...
 *   }
 * };
 * \endcode
*/
#define sunder_require(...)                         \
    static constexpr auto sunder_require =          \
        ::sunder::__impl::SystemRequirements(__VA_ARGS__)


/* Implemention Definitions */

namespace __impl {

/* Represents the elements of a Scene.
 *
 * Wraps up the 3 type groups we care about, so we can pass them around as a
 * single type paramater. This type is everywhere so get used to it!
 */
template<typename components_set_t,
         typename systems_set_t,
         typename tags_set_t>
struct Elements {
    using ComponentsSet = components_set_t;
    using SystemsSet = systems_set_t;
    using TagsSet = tags_set_t;

    components_set_t components_;
    systems_set_t systems_;
    tags_set_t tags_;

    template<typename... components_t,
             typename... systems_t,
             typename... tags_t>
    constexpr Elements(Components<components_t...>,
                       Systems<systems_t...>,
                       Tags<tags_t...>):
        components_(Components<components_t...>{}),
        systems_(Systems<systems_t...>{}),
        tags_(Tags<tags_t...>{}) {}

    constexpr Elements():
        components_(components_set_t{}),
        systems_(systems_set_t{}),
        tags_(tags_set_t{}) {}
};

/* Represents the requirements a System can have.
 *
 * A simple wrapper like Elements, this gets converted into the more useful
 * `SysReq`.
 */
template<typename reads_set_t,
         typename writes_set_t,
         typename depends_set_t,
         typename tags_set_t>
struct SystemRequirements {
    reads_set_t reads;
    writes_set_t writes;
    depends_set_t depends;
    tags_set_t tags;

    template<typename... reads_t,
             typename... writes_t,
             typename... depends_t,
             typename... tags_t>
    constexpr SystemRequirements(Read<reads_t...> reads_,
                                 Write<writes_t...> writes_,
                                 Depend<depends_t...> depends_,
                                 Tags<tags_t...> tags_):
        reads(reads_),
        writes(writes_),
        depends(depends_),
        tags(tags_) {}
};

/* Represents the requirements of a system.
 *
 * The requirements for a system are represented as a collection of bitsets.
 */
template<typename elements_t>
struct SysReq {
    using components_set_t = typename elements_t::ComponentsSet;
    using systems_set_t = typename elements_t::SystemsSet;
    using tags_set_t = typename elements_t::TagsSet;

    __impl::Bitset<components_set_t::length> reads;
    __impl::Bitset<components_set_t::length> writes;
    __impl::Bitset<systems_set_t::length> depends;
    __impl::Bitset<tags_set_t::length> tags;

    template<typename reads_t,
             typename writes_t,
             typename depends_t,
             typename tags_t>
    constexpr SysReq(SystemRequirements<reads_t, writes_t, depends_t, tags_t> reqs):
        reads(reqs.reads.subset_of(components_set_t{})),
        writes(reqs.writes.subset_of(components_set_t{})),
        depends(reqs.depends.subset_of(systems_set_t{})),
        tags(reqs.tags.subset_of(tags_set_t{})) {}
};

template<typename elements_t, size_t... index>
constexpr auto sysreqs_impl(std::index_sequence<index...>) {
    std::array<SysReq<elements_t>, elements_t::SystemsSet::length> result = {
        SysReq<elements_t>(elements_t::SystemsSet
                           ::template at<index>::sunder_require)...
    };
    return result;
}

/* The named constructor for `SysReq`.
 */
template<typename elements_t>
constexpr auto sysreqs() {
    if constexpr (elements_t::SystemsSet::length == 0) {
        return std::array<SysReq<elements_t>, 0>{};
    } else {
        return sysreqs_impl<elements_t>(
            std::make_index_sequence<elements_t::SystemsSet::length>());
    }
}

template<typename elements_t>
struct Manager;

/* The system instances in a scene.
 *
 * Wraps around a simple tuple.
 */
template<typename systems_set_t>
struct SystemData {
    using container_t = typename systems_set_t::tuple;

    container_t data;

    template<typename system_t>
    auto& get() {
        return std::get<system_t>(data);
    }

    template<typename... systems_t>
    SystemData(Systems<systems_t...>): data() {}
};

/* Aliases to make it clearer what the size_t represents. */
using euid_t = size_t;
using cuid_t = size_t;

/* Represents an entity in the Scene.
 *
 * This type never escapes, rather clients are given an `EntityHandle`, which
 * provides access to the Entity it represents. This structure is only used
 * internally.
 */
template<typename components_set_t, typename tags_set_t>
struct Entity {
    using components_t = __impl::Bitset<components_set_t::length>;
    using tags_t = __impl::Bitset<tags_set_t::length>;

    bool is_alive;
    cuid_t cuid;
    components_t components;
    tags_t tags;

    /* Reset an Entity
     *
     * This is used on dead entities when we want to reuse them.
     */
    void clear() {
        is_alive = true;
        components = components_t{};
        tags = tags_t{};
    }

    template<typename... components_t, typename... tags_t>
    constexpr Entity(Components<components_t...>,
                     Tags<tags_t...>):
        is_alive(true), cuid(0), components(), tags() {}
};

/* The entities and component data in a scene.
 *
 * Both components and entities are stored in this structure to simplify
 * handling. TODO(c) Move these apart?
 */
template<typename components_set_t, typename tags_set_t>
struct EntityData {

    /* Get a component.
     *
     * Gets the component for the given entity id.
     */
    template<typename component_t>
    component_t& get(euid_t id) {
        return
            std::get<std::vector<component_t>>(components)[entities[id].cuid];
    }

    /* Add a component or tag.
     */
    template<typename part_t>
    void add(euid_t, part_t&&);

    /* Delete the component or tag.
     */
    template<typename part_t>
    void del(euid_t);

    /* Create a new Entity and return its id.
     */
    euid_t create();

    /* Kill the entity.
     */
    void destroy(euid_t id)  {
        entities[id].is_alive = false;
    }

    /* Remove dead entities and pack live ones together.
     */
    void refresh();

    /* Call the provided function with all entities matching the given
     * requirements.
     */
    template<typename manager_t,
             typename components_t,
             typename tags_t,
             typename fn_t>
    void for_each(manager_t& manager,
                  const components_t& components,
                  const tags_t& tags,
                  fn_t&& fn);

    template<typename... components_t, typename... tags_t>
    EntityData(Components<components_t...>, Tags<tags_t...>):
        live_tail(0), curr_tail(0), max_tail(0),
        entities(),
        components() {}

private:
    using entity_container_t =
        std::vector<Entity<components_set_t, tags_set_t>>;
    using component_container_t = typename
        decltype(components_set_t{}.template map<std::vector>())
        ::tuple;

    size_t live_tail;
    size_t curr_tail;
    size_t max_tail;
    entity_container_t entities;
    component_container_t components;
};

/* Represents internal manager.
 * Holds `SystemData` and `EntityData`.
 */
template<typename elements_t>
struct Manager {
    using Elements = elements_t;

    /* Perform cleanup operations.
     *
     * TODO(c) extend to cleanup wasted memory?
     */
    void sync() { entities_.refresh(); }

    /* Execute the given function for all entities matching requirements.
     */
    template<typename components_t,
             typename tags_t,
             typename fn_t>
    void for_entities(const components_t& components,
                      const tags_t& tags,
                      fn_t&& fn) {
        entities_.for_each(*this, components, tags, std::forward<fn_t>(fn));
    }

    /* Get a reference to SystemData.
     */
    auto& systems() { return systems_; }

    /* Get a reference to EntityData.
     */
    auto& entities() { return entities_; }

    Manager(elements_t elements):
        entities_(elements.components_, elements.tags_),
        systems_(elements.systems_) {}

private:
    using components_set_t = typename elements_t::ComponentsSet;
    using systems_set_t = typename elements_t::SystemsSet;
    using tags_set_t = typename elements_t::TagsSet;

    EntityData<components_set_t, tags_set_t> entities_;
    SystemData<systems_set_t> systems_;
};

/* Represents a steady clock for use in the Scene loop.
 */
struct Timer {
    using clock_t = std::chrono::steady_clock;
    using time_t = clock_t::time_point;
    using duration_t = clock_t::duration;

    constexpr static double num = clock_t::period::num;
    constexpr static double den = clock_t::period::den;
    constexpr static double ratio = num / den;

    Timer(size_t max_size_):
        average(max_size_),
        max_size(max_size_),
        curr(0),
        prev(clock_t::now()) {}

    /* Update the timer, and return the last trigger length.
     */
    double update();

    /* Get the current average FPS calculation.
     */
    double fps() const;

    /* Set number of frame times to use to calculate FPS.
     */
    void set_sample_size(size_t max_size_) {
        max_size = max_size_;
        average.resize(max_size, duration_t::zero());
    }

  private:
    std::vector<duration_t> average;
    size_t max_size;
    size_t curr;
    time_t prev;
};

} // namespace __impl

/* Public Definitions */

/** Represents the data in the Scene.
 *
 * Data includes system instances, components, and entities.
 */
template<typename elements_t>
struct Manager;

/** Represents an Entity in the Scene.
 *
 * This is a wrapper type which implements the `Entity` concept.
 */
template<typename elements_t>
struct EntityHandle {
    friend struct Manager<elements_t>;
    friend struct __impl::EntityData<typename elements_t::ComponentsSet,
                                     typename elements_t::TagsSet>;

    /** Get a component.
     * \return a reference to the requested component.
     */
    template<typename component_t>
    component_t& get() {
        return manager
            .entities()
            .template get<component_t>(id);
    }

    /** Add components & tags to this Entity.
     *
     * Takes a variadic number of arguments of component and tag types and adds
     * them to the Entity.
     */
    template<typename... parts_t>
    void add(parts_t&&... part_) {
        (void)
        (...
         + [&](auto&& part) {
               manager
                   .entities()
                   .template add<parts_t>(id, std::forward<parts_t>(part));
               return 0;
           }(std::forward<parts_t>(part_)));
    }

    /** Removes components & tags from this Entity.
     *
     * Takes a variadic number of type arguments of component and tag types and
     * removes them from the Entity.
     */
    template<typename... parts_t>
    void remove() {
        (void)
        (...
         + [&]() {
               manager.entities().template del<parts_t>(id);
               return 0;
           }());
    }

    /** Destroy this Entity.
     *
     * The Entity is guaranteed to be valid until the next frame even after this
     * call. Cleanup of dead Entities occurs at the end of a frame, rather than
     * when this function is called.
     */
    void destroy() {
        manager.entities().destroy(id);
    }

private:
    constexpr EntityHandle(__impl::Manager<elements_t>& manager_,
                           __impl::euid_t id_):
        manager(manager_), id(id_) {}

    using components_set_t = typename elements_t::ComponentsSet;
    using tags_set_t = typename elements_t::TagsSet;

    __impl::Manager<elements_t>& manager;
    __impl::euid_t id;
};

/** Represents a Scene.
 *
 * A Scene is tasked with keeping time, entity data, and executing systems.
 */
template<typename elements_t>
class Scene;

/** Represents the time in Scene.
 */
struct Timer {
    template<typename elements_t>
    friend struct Scene;

    /** Get the last frame time delta.
     * \return a double representing time (in seconds) since last frame.
     */
    double delta() const { return delta_; }

    /** Get a calculation of FPS.
     * \return a double representing FPS.
     */
    double fps() const {
        return timer.fps();
    }

    /** Set the sample buffer size.
     *
     * Set the number of samples to store for use in FPS calculations.
     */
    void set_sample_count(size_t sample_count) {
        timer.set_sample_size(sample_count);
    }

private:
    __impl::Timer& timer;
    double delta_;

    Timer(__impl::Timer& timer_, double delta__):
        timer(timer_), delta_(delta__) {}
};


template<typename elements_t>
struct Manager {
    friend struct Scene<elements_t>;

    /** Get a reference to a system instance.
     * \return a reference to the system.
     */
    template<typename system_t>
    system_t& get_system() {
        return manager.systems().template get<system_t>();
    }

    /** Execute the given function for all entities.
     *
     * \param system a pointer to a struct containing a `sunder_require` call.
     * \param fn a function taking one paramater
     *
     * The provided function should take one paramater (type `auto`) which will
     * be a type implementing the `Entity` concept.
     */
    template<typename system_t, typename fn_t>
    void for_entities(const system_t*, fn_t&& fn) {
        auto reqs = __impl::SysReq<elements_t>(system_t::sunder_require);
        manager.for_entities(reqs.reads | reqs.writes,
                             reqs.tags,
                             std::forward<fn_t>(fn));
    }

    /** Create an entity in the Scene.
     * \return a type implementing the `Entity` concept.
     */
    auto create_entity() {
        return EntityHandle<elements_t>(manager,
                                        manager.entities().create());
    }

private:
    __impl::Manager<elements_t>& manager;

    Manager(__impl::Manager<elements_t>& manager_):
        manager(manager_) {}
};


template<typename elements_t>
struct Scene {
    static_assert(elements_t::SystemsSet::length > 0,
                  "Must supply a system to run");
private:

    template<typename data_t>
    using method_cb_t = int (data_t::*)(Scene<elements_t>&);

    using cb_t = int (*)(Scene<elements_t>&);

public:

    /** Get an accessor to time within the Scene.
     * \return a handle to time features (`Timer`)
     */
    Timer timer() {
        return Timer(timer_, delta_);
    }

    /** Get an accessor to data within the Scene.
     * \return a handle to data features (`Manager`)
     */
    Manager<elements_t> manager() {
        return Manager<elements_t>(manager_);
    }

    /** Enter the main loop.
     *
     * Executes all callbacks and systems until non-zero result is returned.
     * Upon non-zero result, the loop exits and this function returns with the
     * result code.
     *
     * \return exit code provided by exiting feature
     */
    int run();

    /** Register a function callback.
     *
     * Registers a callback function to be invoked at the beginning of a frame
     * (before systems). The function should have the signature: `auto& -> int`,
     * where the paramater is a `Scene` type.
     */
    template<cb_t callback>
    void frame_start(void* data = nullptr) { set_frame_start(data, callback); }

    /** Register a method callback.
     *
     * Registers a callback method to be invoked at the beginning of a frame
     * (before systems).
     */
    template<class data_t, method_cb_t<data_t> method>
    void frame_start(data_t* data) {
        set_frame_start(data, start_method_cb<data_t, method>);
    }

    /** Register a function callback.
     *
     * Registers a callback function to be invoked at the ending of a frame
     * (after all systems). The function should have the signature: `auto& ->
     * int`, where the paramater is a `Scene` type.
     */
    template<cb_t callback>
    void frame_end(void* data = nullptr) {
        set_frame_end(data, callback);
    }

    /** Register a method callback.
     *
     * Registers a callback method to be invoked at the ending of a frame
     * (after all systems).
     */
    template<class data_t, method_cb_t<data_t> method>
    void frame_end(data_t* data) {
        set_frame_end(data, end_method_cb<data_t, method>);
    }

    /** Construct a Scene.
     *
     * \param components the list of components available to entities.
     * \param systems the list of systems the scene should execute.
     * \param tags the list of tags available to entities.
     */
    template<typename... components_t,
             typename... systems_t,
             typename... tags_t>
    Scene(Components<components_t...> components,
          Systems<systems_t...> systems,
          Tags<tags_t...> tags):
        manager_(elements_t(components, systems, tags)),
        timer_(60), delta_(0.0),
        start_data(nullptr), end_data(nullptr), start(nullptr), end(nullptr) {}

    Scene():
        manager_(elements_t()),
        timer_(60), delta_(0.0),
        start_data(nullptr), end_data(nullptr), start(nullptr), end(nullptr) {}

    Scene(Scene&) = delete;
    Scene(Scene&&) = delete;
    Scene& operator =(Scene&) = delete;

private:
    __impl::Manager<elements_t> manager_;

    __impl::Timer timer_;
    double delta_;

    void* start_data;
    void* end_data;
    cb_t start;
    cb_t end;

    static constexpr auto requirements = __impl::sysreqs<elements_t>();

    template<typename data_t, method_cb_t<data_t> method>
    static int start_method_cb(Scene<elements_t>& scene) {
        return (static_cast<data_t*>(scene.start_data)->*method)(scene);
    }

    template<typename data_t, method_cb_t<data_t> method>
    static int end_method_cb(Scene<elements_t>& scene) {
        return (static_cast<data_t*>(scene.end_data)->*method)(scene);
    }

    void set_frame_start(void* data_, cb_t callback) {
        start_data = data_;
        start = callback;
    }

    void set_frame_end(void* data_, cb_t callback) {
        end_data = data_;
        end = callback;
    }
};


/** Get components from an entity.
 * \return a tuple holding references to requested components.
 */
template<typename... components_t, typename elements_t>
std::tuple<components_t&...> get(EntityHandle<elements_t>& handle) {
    return { handle.template get<components_t>()... };
}

/** Get system from data manager.
 * \return a reference to the system.
 */
template<typename system_t, typename elements_t>
system_t& get(Manager<elements_t>& manager) {
    return manager.template get_system<system_t>();
}



/* Deduction Guides */

template<typename... components_t,
         typename... systems_t,
         typename... tags_t>
Scene(Components<components_t...> components,
      Systems<systems_t...> systems,
      Tags<tags_t...> tags)
    -> Scene<__impl::Elements<
                 Components<components_t...>,
                 Systems<systems_t...>,
                 Tags<tags_t...>>>;

namespace __impl {

template<typename... components_t,
         typename... systems_t,
         typename... tags_t>
Elements(Components<components_t...>,
         Systems<systems_t...>,
         Tags<tags_t...>)
    -> Elements<Components<components_t...>,
                Systems<systems_t...>,
                Tags<tags_t...>>;

template<typename... reads_t,
         typename... writes_t,
         typename... depends_t,
         typename... tags_t>
SystemRequirements(Read<reads_t...> reads_,
                   Write<writes_t...> writes_,
                   Depend<depends_t...> depends_,
                   Tags<tags_t...> tags_)
    -> SystemRequirements<Read<reads_t...>,
                          Write<writes_t...>,
                          Depend<depends_t...>,
                          Tags<tags_t...>>;

template<typename... systems_t>
SystemData(Systems<systems_t...>)
    -> SystemData<Systems<systems_t...>>;


template<typename... components_t, typename... tags_t>
Entity(Components<components_t...>,
       Tags<tags_t...>)
    -> Entity<Components<components_t...>, Tags<tags_t...>>;

template<typename... components_t, typename... tags_t>
EntityData(Components<components_t...>, Tags<tags_t...>)
    -> EntityData<Components<components_t...>, Tags<tags_t...>>;

} // namspace __impl


/* Inline Definitions */

namespace __impl {

template<size_t size>
template<typename... value_t>
constexpr Bitset<size>::Bitset(value_t&&... value): bits{0} {
    static_assert((... && std::is_convertible_v<value_t, bool>),
                  "Type must be convertible to bool");
    size_t i = 0;
    (void)
    (... && [&, value]() {
                bits[i / CHAR_BIT] +=
                        static_cast<unsigned char>(static_cast<bool>(value))
                        << (i % 8);
                return ++i;
            }());
}

template<size_t size>
constexpr void Bitset<size>::set(size_t index, bool val) {
    if (val) {
        bits[(index / 8)] |= static_cast<unsigned char>(1 << (index % 8));
    } else {
        bits[(index / 8)] &= static_cast<unsigned char>(~(1 << (index % 8)));
    }
}

template<size_t size>
constexpr Bitset<size> Bitset<size>::operator ~() const {
    Bitset<size> result;
    for (size_t i = 0; i < bits.size(); ++i) {
        result.bits[i] = static_cast<unsigned char>(~bits[i]);
    }
    return result;
}

template<size_t size>
constexpr Bitset<size> Bitset<size>::operator |(Bitset<size> other) const {
    Bitset<size> result;
    for (size_t i = 0; i < bits.size(); ++i) {
        result.bits[i] = bits[i] | other.bits[i];
    }
    return result;
}

template<size_t size>
constexpr Bitset<size> Bitset<size>::operator &(Bitset<size> other) const {
    Bitset<size> result;
    for (size_t i = 0; i < bits.size(); ++i) {
        result.bits[i] = bits[i] & other.bits[i];
    }
    return result;
}

template<size_t size>
constexpr bool Bitset<size>::operator <=(Bitset<size> other) const {
    for (size_t i = 0; i < bits.size(); ++i) {
        if (bits[i] != (bits[i] & other.bits[i])) {
            return false;
        }
    }
    return true;
}

template<size_t size>
constexpr bool Bitset<size>::operator ==(Bitset<size> other) const {
    if ((bits.back() & extra) ^ (other.bits.back() & extra)) {
        return false;
    }
    for (size_t i = 0; i < bits.size() - 1; ++i) {
        if (other.bits[i] ^ bits[i]) {
            return false;
        }
    }
    return true;
}

template<typename components_set_t, typename tags_set_t>
template<typename part_t>
inline void EntityData<components_set_t, tags_set_t>::
add(euid_t id, part_t&& part) {
    if constexpr (components_set_t{}.template contains<part_t>()) {
        get<part_t>(id) = std::forward<part_t>(part);
        entities[id]
            .components
            .set(components_set_t::template index_of<part_t>(),
                 true);
    } else {
        entities[id]
            .tags
            .set(tags_set_t::template index_of<part_t>(),
                 true);
    }
}

template<typename components_set_t, typename tags_set_t>
template<typename part_t>
inline void EntityData<components_set_t, tags_set_t>::
del(euid_t id) {
    if constexpr (components_set_t{}.template contains<part_t>()) {
        entities[id]
            .components
            .set(components_set_t::template index_of<part_t>(), false);
    } else {
        entities[id]
            .tags
            .set(tags_set_t::template index_of<part_t>(), false);
    }
}

template<typename components_set_t, typename tags_set_t>
inline euid_t EntityData<components_set_t, tags_set_t>::
create() {
    if (curr_tail >= max_tail) {
        entities.emplace_back(components_set_t{}, tags_set_t{});
        if (components_set_t::length >= 0
            && std::get<0>(components).size() <= max_tail) {
            components_set_t{}
            .for_each(
                [&](auto ty, size_t) {
                    auto& vec =
                        std::get<
                            std::vector<typename decltype(ty)::type>
                        >(components);
                    vec.resize((vec.capacity() + 1) * 2);
                });
        }
        entities.back().cuid = max_tail;
        ++max_tail;
    } else {
        entities[curr_tail].clear();
    }
    return curr_tail++;
}

template<typename components_set_t, typename tags_set_t>
inline void EntityData<components_set_t, tags_set_t>::
refresh() {
    size_t begin = 0;
    size_t end = curr_tail;

    while (begin < end) {
        if (entities[begin].is_alive) {
            ++begin;
        } else {
            std::swap(entities[begin], entities[--end]);
        }
    }

    live_tail = end;
    curr_tail = end;
}

template<typename components_set_t, typename tags_set_t>
template<typename manager_t,
         typename components_t,
         typename tags_t,
         typename fn_t>
inline void EntityData<components_set_t, tags_set_t>::
for_each(manager_t& manager,
         const components_t& components_req,
         const tags_t& tags_req,
         fn_t&& fn) {
    for (size_t i = 0; i < live_tail; ++i) {
        if (components_req <= entities[i].components
            && tags_req <= entities[i].tags) {
            auto handle =
                EntityHandle<typename manager_t::Elements>(manager, i);
            std::forward<fn_t>(fn)(handle);
        }
    }
}

inline double Timer::update() {
    if (curr >= max_size) {
        curr = 0;
    }

    time_t now = clock_t::now();
    average[curr] = now - prev;
    prev = now;
    return static_cast<double>(average[curr++].count()) / Timer::den;
}

inline double Timer::fps() const {
    clock_t::rep total = 0.0;
    for (const auto& sample : average) {
        total += sample.count();
    }
    return 1
        / ((static_cast<double>(total) / static_cast<double>(max_size))
           * Timer::ratio);
}

} // namespace __impl

#ifdef SUNDER_SINGLE_THREADED

template<typename elements_t>
inline int Scene<elements_t>::run() {
    using namespace __impl;

    int result = 0;

    Bitset<elements_t::SystemsSet::length> already_run;
    Bitset<elements_t::SystemsSet::length> finished = ~already_run;
    bool cycle = true;
    bool running = true;

    auto systems = typename elements_t::SystemsSet{};

    while (running) {
        if (start) {
            running &= !start(*this);
        }

        while (already_run != finished) {
            systems.for_each(
                [&](auto ty, size_t index) {
                    if (!already_run.get(index)) {
                        if (requirements[index].depends <= already_run) {
                            running &= !manager_
                                .systems()
                                .template get<typename decltype(ty)::type>()
                                .exec(*this);
                            already_run.set(index, true);
                            cycle = false;
                        }
                    }
                });
            if (cycle) {
                fprintf(stderr, "Error: %d\n", already_run.bits[0]);
                exit(1);
            }
            cycle = true;
        }

        already_run = ~already_run;
        manager_.sync();
        delta_ = timer_.update();
        if (end) {
            running &= !end(*this);
        }
    }

    return result;
}

#else

template<typename elements_t>
inline int Scene<elements_t>::run() {
    using namespace __impl;

    int result = 0;

    Bitset<elements_t::SystemsSet::length> already_run;
    Bitset<elements_t::SystemsSet::length> finished = ~already_run;
    bool cycle = true;
    bool running = true;

    auto systems = typename elements_t::SystemsSet{};

    std::array<std::future<int>, elements_t::SystemsSet::length> returns;
    Bitset<elements_t::SystemsSet::length> outstanding;

    while (running) {
        if (start) {
            running &= !start(*this);
        }

        while (already_run != finished) {
            systems.for_each(
                [&](auto ty, size_t index) {
                    if (!already_run.get(index) && !outstanding.get(index)) {
                        if (requirements[index].depends <= already_run) {
                            returns[index] =
                                std::async(
                                    std::launch::async,
                                    [&]() {
                                        return manager_
                                            .systems()
                                            .template get<typename decltype(ty)::type>()
                                            .exec(*this);
                                    });
                            outstanding.set(index, true);
                            cycle = false;
                        }
                    }
                });
            if (cycle && outstanding == decltype(outstanding){}) {
                fprintf(stderr, "Error: %d\n", already_run.bits[0]);
                exit(1);
            }
            bool breakout = true;
            while (breakout) {
                for (size_t i = 0; i < elements_t::SystemsSet::length; ++i) {
                    if (outstanding.get(i) &&
                        returns[i].wait_for(std::chrono::seconds::zero()) ==
                        std::future_status::ready) {
                        already_run.set(i, true);
                        outstanding.set(i, false);
                        running &= !returns[i].get();
                        breakout = false;
                    }
                }
            }
            cycle = true;
        }

        already_run = ~already_run;
        manager_.sync();
        delta_ = timer_.update();
        if (end) {
            running &= !end(*this);
        }
    }

    return result;
}

#endif // SUNDER_SINGLE_THREADED

} // namespace sunder
