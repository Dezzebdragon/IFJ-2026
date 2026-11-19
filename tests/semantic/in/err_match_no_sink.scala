import ifj26.*

def f(v: Int): Int =
  v match
    case 0 => 1
    case n: Int => 2

@main
def main(): Unit =
  val ok = 0
