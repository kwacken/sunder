;; foldl
;; fn[acc . e -> acc] . acc . list-of e -> acc
(define (foldl fn init lst)
  (if (null? lst)
      init
      (foldl fn (fn init (car lst)) (cdr lst))))

;; filter
;; fn[e -> bool] . list-of e -> list-of e
(define (filter fn? lst)
  (let loop ((lst lst)
             (acc '()))
    (cond
     ((null? lst) acc)
     ((fn? (car lst)) (loop (cdr lst) (cons (car lst) acc)))
     (else (loop (cdr lst) acc)))))

;; map-and
;; fn[e -> bool] . list-of e -> bool
(define (map-and fn lst)
  (call-with-current-continuation
   (lambda (abort)
     (foldl (lambda (b x) (or (and b (fn x)) (abort #f)))
            #t
            lst))))

;; string-join
;; string . list-of string -> string
(define (string-join seperator lst)
  (if (null? lst)
      ""
      (foldl (lambda (base next)
               (string-append base seperator next))
             (car lst)
             (cdr lst))))

;; find
;; fn[x -> bool] . list-of x -> (x . nat) | bool(#f)
(define (find fn lst)
  (call-with-current-continuation
   (lambda (found)
     (foldl (lambda (i x)
              (if (fn x)
                  (found (cons x i))
                  (+ i 1)))
            0
            lst)
     #f)))

;; A type is a basetype and a set of properties a type can have
;; Lifted mostly from chibi-ffi utility
(define (make-type) (make-vector 4 #f))

(define (type-base type) (vector-ref type 0))
(define (type-pointer? type) (vector-ref type 1))
(define (type-array type) (vector-ref type 2))
(define (type-template type) (vector-ref type 3))
(define (type-index type) (vector-ref type 4))
(define (type-index-set! type i) (vector-set! type 4 i))

(define (spec->type type . o)
  (let ((res (make-type)))
    (if (pair? o)
        (type-index-set! res (car o)))
    (let lp ((type type))
      (define (next) (if (null? (cddr type)) (cadr type) (cdr type)))
      (case (and (pair? type) (car type))
        ((pointer)
         (vector-set! res 1 #t)
         (lp (next)))
        ((array)
         (vector-set! res 2 (if (pair? (cddr type)) (car (cddr type)) #t))
         (lp (cadr type)))
        ((template)
         (vector-set! res 3 (cadr type))
         (lp (cddr type)))
        (else
         (let ((base (if (and (pair? type) (null? (cdr type)))
                         (car type)
                         type)))
           (vector-set! res 0 base)
           res))))))


(define (type-base type) (vector-ref type 0))
(define (type-pointer? type) (vector-ref type 1))
(define (type-array type) (vector-ref type 2))
(define (type-template type) (vector-ref type 3))

(define (type->string type)
  (string-append
   (symbol->string (type-base type))
   (if (type-template type)
       (string-append "<"
                      (string-join ", " (map (lambda (ty)
                                               (type->string (spec->type ty)))
                                             (type-template type)))
                      ">"))
   (if (type-pointer? type) "*")))

(define (spec->string type)
  (type->string (spec->type type)))

;; Represents a C++ struct field
;; name - symbol
;; type - spec
;; dflt - string
(define-record-type :field-spec
  (field-spec name type dflt)
  field-spec?
  (name field-spec-name)
  (type field-spec-type)
  (dflt field-spec-dflt))

;; Broken?
(define (field-spec->string spec)
  (string-append
   (spec->string (field-spec-type spec))
   " "
   (symbol->string (field-spec-name spec))
   " = " (field-spec-dflt spec) ";"))

;; Represents a Component
;; name - symbol
;; specs - list-of field-spec
(define-record-type :component
  (component name specs)
  component?
  (name component-name)
  (specs component-specs))

;; Represents a Tag
;; name - symbol
(define-record-type :tag
  (tag name)
  tag?
  (name tag-name))

;; Represents a requirement for a system
;; type - symbol, one-of read | write | depend | tag
;; body - list-of symbol
(define-record-type :req
  (req type body)
  req?
  (type req-type)
  (body req-body))

(define (req->string req)
  (define (type->string type)
    (case type
      ((read) "Read")
      ((write) "Write")
      ((depend) "Depend")
      ((tag) "Tags")
      (else "")))
  (string-append "sunder::"
                 (type->string (req-type req))
                 "<"
                 (string-join ", " (map symbol->string (req-body req)))
                 ">()"))

;; Represents a System
;; name - symbol
;; reqs - list-of req
;; impl - string | #f
(define-record-type :system
  (system name reqs impl)
  system?
  (name system-name)
  (reqs system-reqs)
  (impl system-impl))

;; Represents a Scene type
(define-record-type :scene
  (scene name impl components tags systems)
  scene?
  (name scene-name)
  (impl scene-impl)
  (components scene-components)
  (tags scene-tags)
  (systems scene-systems))

;; scene-make
;; symbol . string . list-of :component | :tag | :systems -> :scene
(define (scene-make name impl lst)
  (let loop ((components '())
             (tags '())
             (systems '())
             (lst lst))
    (if (null? lst) (scene name impl components tags systems)
        (let ((next (car lst))
              (rest (cdr lst)))
          (cond
           ((component? next) (loop (cons next components)
                                    tags systems rest))
           ((tag? next) (loop components
                              (cons next tags)
                              systems rest))
           ((system? next) (loop components tags
                                 (cons next systems)
                                 rest))
           (else (error "Must be either a component, tag, or system" next)))))))

