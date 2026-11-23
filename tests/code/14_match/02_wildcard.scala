import ifj26.*

@main def main(): Unit =
  val x = 9

  val r = x match
    case 1 => "one"
    case 2 => "two"
    case _ => "other"
  print(r)
  print("\n")
