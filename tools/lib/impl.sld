(define-library (impl)
  (export foldl filter map-and string-join find
          field-spec->string req->string
          scene-make scene? scene-name scene-impl
          scene-components scene-tags scene-systems
          field-spec field-spec? field-spec-name field-spec-type field-spec-dflt
          component component? component-name component-specs
          tag tag? tag-name
          req req? req-type req-body
          system system? system-name system-reqs system-impl)
  (import (scheme small))
  (include "impl.scm"))
