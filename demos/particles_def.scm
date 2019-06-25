(import (sunder))

(define-scene Particles "particles_impl.hpp"
  (define-component Pos (double x "0.0") (double y "0.0"))
  (define-component Velocity (double x "0.0") (double y "0.0"))
  (define-component Accel (double x "0.0") (double y "0.0"))
  (define-component Size (double size "0.0"))
  (define-component Color (uint8_t red "0") (uint8_t green "0") (uint8_t blue "0"))
  (define-component Life (double life "4.0"))

  (define-system Move ((read Velocity) (write Pos))
    "particles::move")
  (define-system Accelerate ((read Accel) (write Velocity))
    "particles::accel")
  (define-system Damage ((write Life))
    "particles::damage")
  (define-system Fade ((read Life) (write Size) (depend Damage))
    "particles::fade")
  (define-system Draw ((read Pos Size Color) (depend Fade Move Accelerate))
    "particles::draw"))

