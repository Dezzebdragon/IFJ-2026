import ifj26.*

def f(v: Int): Double =
  v match
    case 0 => 1
    case 1 => 2.5
    case _ => 3

@main
def main(): Unit =
  val ok = 0
