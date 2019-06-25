(define (elements-type scene)
  (let ((components (scene-components scene))
        (tags (scene-tags scene))
        (systems (scene-systems scene)))
    (string-append
"sunder::__impl::Elements<
    sunder::Components<" (string-join ", "
                                      (map (lambda (x)
                                             (symbol->string (component-name x)))
                                           components))
">,
    sunder::Systems<" (string-join ", "
                                   (map (lambda (x)
                                          (symbol->string (system-name x)))
                                        systems))
">,
    sunder::Tags<" (string-join ", "
                                (map (lambda (x)
                                       (symbol->string (tag-name x)))
                                     tags))
">>")))

(define (generate-head scene)
  (let ((impl (scene-impl scene)))
    (string-append
"#pragma once
#include <sunder.hpp>

#include <" impl ">
")))

(define (generate-tail scene)
    (string-append
"using Scene = sunder::Scene<" (elements-type scene) ">;
using Manager = sunder::Manager<" (elements-type scene) ">;
using Entity = sunder::EntityHandle<" (elements-type scene) ">;
"))

(define (generate-components scene)
  (string-join
   "\n"
   (map (lambda (component)
          (let ((name (symbol->string (component-name component)))
                (fields (map (lambda (x)
                               (string-append
                                (symbol->string (field-spec-type x))
                                " "
                                (symbol->string (field-spec-name x))
                                " = " (field-spec-dflt x) ";"))
                               (component-specs component))))
            (string-append
             "struct " name " {\n    "
             (string-join "\n    " fields) "\n};\n")))
        (scene-components scene))))

(define (generate-tags scene)
  (string-join
   "\n"
   (map (lambda (tag)
          (let ((name (symbol->string (tag-name tag))))
            (string-append "struct " name "{};\n")))
        (scene-tags scene))))

(define (generate-systems scene)
  (string-join
   "\n "
   (map (lambda (system)
          (let* ((name (symbol->string (system-name system)))
                 (impl (system-impl system))
                 (reqs (string-join ",\n                   "
                                    (map (lambda (to-make)
                                           (let ((found (find (lambda (r) (symbol=? (req-type r)
                                                                           to-make))
                                                              (system-reqs system))))
                                           (if found
                                               (req->string (car found))
                                               (req->string (req to-make '())))))
                                         '(read write depend tag)))))
            (string-append "struct " name "{\n"
                           "    sunder_require(" reqs ");\n\n"
                           "    template<typename scene_t>\n"
                           "    int exec(scene_t& scene) { return " impl "(scene); }\n"
                           "};\n")))
        (filter (lambda (sys) (system-impl sys))
                (scene-systems scene)))))

;; Generate C++ header representing the Scene
(define (generate-c++ scene)
  (string-append
   (generate-head scene) "\n"
   (generate-components scene) "\n"
   (generate-tags scene) "\n"
   (generate-systems scene) "\n"
   (generate-tail scene)))
