;; id string . define-component | define-tag | define-system
(define-syntax define-scene
  (syntax-rules ()
    ((define-scene name impl elements ...)
     (define (name)
       (scene-make (quote name)
                   impl
                   (map eval '(elements ...)))))))

;; id (type-spec id string) ...
(define-syntax define-component
  (syntax-rules ()
    ((_ name (type1 field1 def1) (type field def) ...)
     (component (quote name)
                (list
                 (field-spec (quote field1) (quote type1) def1)
                 (field-spec (quote field) (quote type) def)
                 ...)))))

;; id
(define-syntax define-tag
  (syntax-rules ()
    ((_ name) (tag (quote name)))))

;; id
;; id (system-requirements...) string
(define-syntax define-system
  (syntax-rules ()
    ((_ name) (system (quote name) '() #f))
    ((_ name (reqs ...) impl)
     (system (quote name)
             (define-system-requirements reqs ...)
             impl))))

;; (read | write | depend | tag id ...)
(define-syntax define-system-requirements
  (syntax-rules (read write depend tag)
    ((_) '())
    ((_ (read names ...) rest ...)
     (cons (req 'read '(names ...))
           (define-system-requirements rest ...)))
    ((_ (write names ...) rest ...)
     (cons (req 'write '(names ...))
           (define-system-requirements rest ...)))
    ((_ (depend names ...) rest ...)
     (cons (req 'depend '(names ...))
           (define-system-requirements rest ...)))
    ((_ (tag names ...) rest ...)
     (cons (req 'tag '(names ...))
           (define-system-requirements rest ...)))))
