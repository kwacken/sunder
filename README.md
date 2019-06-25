# Sunder

A simple, concurrent ECS system with dynamic Scheme definitions. Class final project.

## Requirements

- [Chibi Scheme](https://github.com/ashinn/chibi-scheme) (make && make install... make uninstall)

## Compiling

If it works anywhere except Linux with g++ 8.3.0, I will be surprised.

### Demos

`make <name_of_demo>`!

Available:

- particles
- particles_scheme

### Docs

- `make doc`
- `make clean_doc`

## Overview of Design

The public-facing structure of Sunder is around four classes: Scene, Manager,
Timer, EntityHandle. These four classes wrap internal behavior to provide the
set of interfaces needed by an ECS library. Scene is used for global management,
Manager is for managing resources, Timer is for accessesing the global timer,
and EntityHandle represents some entity within the Scene.

The Scene is described by the types of components, tags, and systems it is
composed of. e.g. `Scene(Components<Pos, Velocity>(), Systems<Move>(),
Tags<>())` in order to create a Scene that has position and velocity components,
executes a Move system on entities, and has no tags.

Systems are defined, in order to provide concurrent behavior, with the
`sunder_require` macro, where they can describe the components they read and
write, the other systems they depend on, and what tags they are interested in.

### Scheme

There is a Scheme DSL which allows you to describe the Scene as you wish to
create it in order to define the minimal amount of template heavy C++ code. The
following is an example of the previous simple scene in Scheme, plus a few goodies:

```scheme
(define-scene MyScene "cpp_interface.hpp" ; Should forward declare function callbacks
  (define-component Pos
    (double x "0.0")
    (double y "0.0"))
  (define-component Velocity ; Declare velocity structure
    (double x "0.0")         ; Field type, name and default value
    (double y "0.0"))

  (define-system Move ((read Velocity) ; Describe system requirements
                       (write Pos))
    "myscene::move")) ; Function callback to use
```

When passed to `./tools/scc` this will generate a header file, that you can
include, which provides definitions for `Scene`, `Entity`, and `Manager` that
you can freely use within your source.

#### Future

Currently, on the non-master branch, there is an implementation for a full or
semi Scheme useage of Sunder. By using Scheme functions instead of C callbacks,
you can invoke Scheme as a System. Of course, you can then mix the code, having
some systems use C++ (things that need to be fast!) and some use Scheme (things
that change often!). A simple system looks like:

```scheme
;; 'scene' is the library generated from scc
;; However, you can generate any name you want!
(import (scheme small) (scene))

(define (hello-world-system-cb scene)
  (let ((manager (MyScene-manager scene)))
    (HelloWorld-for-entities
     manager
     (lambda (entity)
       (let ((pos (entity-Pos entity)))
         (display "Hello World, I got an Entity!\n")
         (display "They've got pos: ")
         (display pos)
         (newline)))))
  #f)
```

Unfortunately, due to a bug in Chibi schemes GC, the current implementation does
not run in a defined manner.


### Diagram

<img width="756px" src="../media/overview.png">

### Post Mortem

Really the only thing I want is to be able to finish the Scheme compiler... It's
very disappointing to spend over a week sleepless just to have the scheme
implementation contain some GC bug that I can't manage to work out.

A rather depressing post-mortem, but there is not really anything to allocate
time to, tools left to build, etc. The product is essentially finished, it just
needs to be able to run!

As far as discussing what is finished and improving that: there are a lot of
little features (you cannot disable concurrency with Scheme, for example), that
would be simple to implement but I just didn't get there. Extra safety features
and checks for system requirements would be great. More optimization around
concurrency and the base system. Etc. Not too many general things, just stuff to
hack at on a wishlist. There is also the half-implemented games to test the
system... None of them ended up being finished because I would find flaws, get
ideas, and proceed to work on fixing/adding those instead of finishing the game.
