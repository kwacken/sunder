(define-library (sunder)
  (export define-scene
          define-component
          define-tag
          define-system define-system-requirements)
  (import (scheme small) (impl))
  (include "sunder.scm"))
