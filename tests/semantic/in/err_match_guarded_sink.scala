import ifj26.*

def f(v: Int): Int =
  v match
    case 0 => 1
    case _ if v > 0 => 2

@main
def main(): Unit =
  val ok = 0
