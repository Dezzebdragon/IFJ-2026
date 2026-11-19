import ifj26.*

@main
def main(): Unit =
  val a = true
  val b = a && false
  val c = a || 1 < 2
  val d = !a && a || a
