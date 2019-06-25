(define-library (scc)
  (export generate-c++
          generate-head
          generate-systems
          generate-components
          generate-tags)
  (import (scheme small) (impl))
  (include "scc.scm"))
