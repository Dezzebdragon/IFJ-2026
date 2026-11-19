import ifj26.*

def f(v: Int): Int =
  v match
    case s: String => 1
    case _ => 2

@main
def main(): Unit =
  val ok = 0
